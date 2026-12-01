import {
  CheckCircleOutlined,
  ClockCircleOutlined,
  CloudUploadOutlined,
  DeleteOutlined,
  ExperimentOutlined,
  FileTextOutlined,
  RobotOutlined,
  SendOutlined,
  StopOutlined,
  WarningOutlined,
} from "@ant-design/icons";
import { useMutation, useQuery, useQueryClient } from "@tanstack/react-query";
import {
  Alert,
  Button,
  Card,
  Checkbox,
  Collapse,
  Divider,
  Empty,
  Input,
  message,
  Progress,
  Select,
  Space,
  Spin,
  Tag,
  Tooltip,
  Typography,
  Upload,
} from "antd";
import type { UploadFile } from "antd";
import dayjs from "dayjs";
import { useEffect, useMemo, useRef, useState } from "react";
import ReactMarkdown from "react-markdown";
import remarkGfm from "remark-gfm";
import { RouteBadge, RunTrace } from "../components/RunRoute";
import {
  buildIndex,
  createChatRun,
  getChatRun,
  getIngestionJob,
  listChatSessionRuns,
  listDocuments,
  listIndexVersions,
  listKnowledgeBases,
  streamRunEvents,
  submitFeedback,
  uploadTemporary,
} from "../api/client";
import type { ChatRun, Citation, KbDocument, KnowledgeBase, RunEvent } from "../types";

interface ChatMessage {
  id: string;
  role: "user" | "assistant";
  content: string;
  citations?: Citation[];
  stages?: Array<Record<string, unknown>>;
  status?: "streaming" | "done" | "failed";
  runId?: string;
  modelName?: string;
  modelBackend?: string;
  generationMode?: "llm" | "local";
  durationMs?: number | null;
}

interface TemporaryProgress {
  kbId: string;
  label: string;
  progress: number;
  stage: string;
}

const starters = [
  "概括这些文档的核心内容",
  "比较所选文档中的关键差异",
  "有哪些结论同时得到多份文档支持？",
];

function messagesFromHistory(runs: ChatRun[]): ChatMessage[] {
  return runs.flatMap((run) => [
    {
      id: `${run.id}-user`,
      role: "user" as const,
      content: run.question,
    },
    {
      id: `${run.id}-assistant`,
      role: "assistant" as const,
      content: run.answer || run.error || "该次运行尚未产生回答。",
      citations: run.citations,
      status: run.status === "succeeded" ? ("done" as const) : ("failed" as const),
      runId: run.id,
      modelName: run.model_name,
      modelBackend: run.model_backend,
      generationMode: run.generation_mode,
      durationMs: run.duration_ms,
    },
  ]);
}

export function ChatPage() {
  const queryClient = useQueryClient();
  const [notice, contextHolder] = message.useMessage();
  const [selectedKbIds, setSelectedKbIds] = useState<string[]>([]);
  const [selectedDocumentIds, setSelectedDocumentIds] = useState<string[]>([]);
  const [messages, setMessages] = useState<ChatMessage[]>([]);
  const [question, setQuestion] = useState("");
  const [sessionId, setSessionId] = useState(
    () => localStorage.getItem("rag-session-id") || crypto.randomUUID(),
  );
  const [uploadFiles, setUploadFiles] = useState<UploadFile[]>([]);
  const [temporaryProgress, setTemporaryProgress] = useState<TemporaryProgress | null>(null);
  const abortRef = useRef<AbortController | null>(null);
  const bottomRef = useRef<HTMLDivElement>(null);

  const knowledgeBases = useQuery({
    queryKey: ["knowledge-bases"],
    queryFn: listKnowledgeBases,
    refetchInterval: 4000,
  });

  const selectedKbKey = selectedKbIds.join(",");
  const historyQuery = useQuery({
    queryKey: ["chat-session-runs", sessionId],
    queryFn: () => listChatSessionRuns(sessionId),
    refetchOnWindowFocus: false,
  });

  const documents = useQuery({
    queryKey: ["chat-documents", selectedKbKey],
    queryFn: async () => {
      const groups = await Promise.all(selectedKbIds.map((id) => listDocuments(id)));
      return groups.flat();
    },
    enabled: selectedKbIds.length > 0,
    refetchInterval: 2500,
  });

  useEffect(() => {
    localStorage.setItem("rag-session-id", sessionId);
  }, [sessionId]);

  useEffect(() => {
    if (!historyQuery.data) return;
    const restored = messagesFromHistory(historyQuery.data);
    setMessages((current) =>
      current.some((item) => item.status === "streaming")
        ? [...restored, ...current]
        : restored,
    );
  }, [historyQuery.data]);

  useEffect(() => {
    bottomRef.current?.scrollIntoView({ behavior: "smooth" });
  }, [messages]);

  useEffect(
    () => () => {
      abortRef.current?.abort();
    },
    [],
  );

  const availableKbs = knowledgeBases.data ?? [];
  const selectedKbs = availableKbs.filter((item) => selectedKbIds.includes(item.id));
  const allReady = selectedKbs.length > 0 && selectedKbs.every((kb) => kb.active_index_version_id);
  const readyDocuments = (documents.data ?? []).filter((item) => item.status === "ready");
  const selectedDocumentCount = selectedDocumentIds.length || readyDocuments.length;
  const isStreaming = messages.some((item) => item.status === "streaming");

  const uploadMutation = useMutation({
    mutationFn: async (files: File[]) => {
      setTemporaryProgress({ kbId: "", label: "上传临时附件", progress: 2, stage: "uploading" });
      const batch = await uploadTemporary(files);
      setSelectedKbIds((current) => [...new Set([...current, batch.knowledge_base_id])]);
      for (let index = 0; index < batch.items.length; index += 1) {
        const item = batch.items[index];
        if (!item.job) continue;
        let job = item.job;
        while (!["succeeded", "failed"].includes(job.status)) {
          await new Promise((resolve) => window.setTimeout(resolve, 500));
          job = await getIngestionJob(job.id);
          setTemporaryProgress({
            kbId: batch.knowledge_base_id,
            label: item.document.filename,
            progress: Math.max(3, Math.round((job.progress + index * 100) / batch.items.length)),
            stage: job.stage,
          });
        }
        if (job.status === "failed") {
          throw new Error(`${item.document.filename}: ${job.error || "解析失败"}`);
        }
      }
      setTemporaryProgress({
        kbId: batch.knowledge_base_id,
        label: "建立临时索引",
        progress: 88,
        stage: "indexing",
      });
      const index = await buildIndex(batch.knowledge_base_id);
      let versions = await listIndexVersions(batch.knowledge_base_id);
      while (!versions.some((item) => item.id === index.id && ["ready", "active"].includes(item.status))) {
        const current = versions.find((item) => item.id === index.id);
        if (current?.status === "failed") {
          throw new Error(current.error || "索引建立失败");
        }
        await new Promise((resolve) => window.setTimeout(resolve, 500));
        versions = await listIndexVersions(batch.knowledge_base_id);
      }
      setTemporaryProgress({
        kbId: batch.knowledge_base_id,
        label: "临时知识库已就绪",
        progress: 100,
        stage: "ready",
      });
      await queryClient.invalidateQueries({ queryKey: ["knowledge-bases"] });
      return batch;
    },
    onSuccess: (batch) => {
      notifySuccess(
        `已上传 ${batch.items.length} 份文档，并完成临时索引。`,
      );
      setUploadFiles([]);
    },
    onError: (error: Error) => {
      notice.error(error.message);
      setTemporaryProgress(null);
    },
  });

  function notifySuccess(content: string) {
    notice.success(content);
  }

  async function sendMessage(prompt = question) {
    if (isStreaming) {
      notice.warning("当前回答仍在生成，请等待完成或先停止当前运行");
      return;
    }
    if (!prompt.trim()) return;
    if (!selectedKbIds.length) {
      notice.warning("请先选择知识库或上传临时附件");
      return;
    }
    if (!selectedKbs.every((kb) => kb.active_index_version_id)) {
      notice.warning("部分知识库尚未完成索引，请先建立索引");
      return;
    }
    const userMessage: ChatMessage = {
      id: crypto.randomUUID(),
      role: "user",
      content: prompt.trim(),
    };
    const assistantId = crypto.randomUUID();
    setMessages((current) => [
      ...current,
      userMessage,
      { id: assistantId, role: "assistant", content: "", status: "streaming" },
    ]);
    setQuestion("");
    const controller = new AbortController();
    abortRef.current = controller;
    let activeRunId: string | undefined;
    try {
      const run = await createChatRun({
        question: prompt.trim(),
        session_id: sessionId,
        scope: {
          knowledge_base_ids: selectedKbIds.filter(
            (id) => !availableKbs.find((kb) => kb.id === id)?.is_temporary,
          ),
          temporary_knowledge_base_ids: selectedKbIds.filter(
            (id) => availableKbs.find((kb) => kb.id === id)?.is_temporary,
          ),
          document_ids: selectedDocumentIds,
        },
      });
      activeRunId = run.id;
      setMessages((current) =>
        current.map((item) =>
          item.id === assistantId
            ? {
                ...item,
                runId: run.id,
                modelName: run.model_name,
                modelBackend: run.model_backend,
                generationMode: run.generation_mode,
                durationMs: run.duration_ms,
              }
            : item,
        ),
      );
      await streamRunEvents(
        run.id,
        (event: RunEvent) => {
          setMessages((current) =>
            current.map((item) => {
              if (item.id !== assistantId) return item;
              if (event.event === "answer.delta") {
                return { ...item, content: item.content + String(event.data.delta ?? "") };
              }
              if (event.event === "answer.completed") {
                return { ...item, content: String(event.data.answer ?? item.content) };
              }
              if (event.event === "citation") {
                const citation = event.data as unknown as Citation;
                const citations = (item.citations ?? []).filter(
                  (current) => current.chunk_id !== citation.chunk_id,
                );
                return { ...item, citations: [...citations, citation] };
              }
              if (event.event === "stage.completed") {
                const stageName = String(event.data.stage ?? "");
                const stages = (item.stages ?? []).filter(
                  (stage) => String(stage.stage ?? "") !== stageName,
                );
                return { ...item, stages: [...stages, event.data] };
              }
              if (event.event === "run.completed") {
                return {
                  ...item,
                  status: "done",
                  durationMs:
                    typeof event.data.duration_ms === "number"
                      ? event.data.duration_ms
                      : item.durationMs,
                  modelName:
                    typeof event.data.model_name === "string"
                      ? event.data.model_name
                      : item.modelName,
                  modelBackend:
                    typeof event.data.model_backend === "string"
                      ? event.data.model_backend
                      : item.modelBackend,
                  generationMode:
                    event.data.generation_mode === "llm" ? "llm" : item.generationMode,
                };
              }
              if (event.event === "error") {
                return {
                  ...item,
                  status: "failed",
                  content: item.content || String(event.data.message ?? "问答失败"),
                };
              }
              return item;
            }),
          );
        },
        controller.signal,
      );
      const completed = await getChatRun(run.id);
      setMessages((current) =>
        current.map((item) =>
          item.id === assistantId
            ? {
                ...item,
                content: completed.answer || item.content,
                citations: completed.citations,
                status: completed.status === "succeeded" ? "done" : "failed",
                modelName: completed.model_name,
                modelBackend: completed.model_backend,
                generationMode: completed.generation_mode,
                durationMs: completed.duration_ms,
              }
            : item,
        ),
      );
    } catch (error) {
      const text = error instanceof Error ? error.message : "问答失败";
      let recovered: Awaited<ReturnType<typeof getChatRun>> | null = null;
      if (activeRunId) {
        try {
          recovered = await getChatRun(activeRunId);
        } catch {
          recovered = null;
        }
      }
      if (recovered?.answer) {
        setMessages((current) =>
          current.map((item) =>
            item.id === assistantId
              ? {
                  ...item,
                  content: recovered!.answer,
                  citations: recovered!.citations,
                  status: recovered!.status === "succeeded" ? "done" : "failed",
                  modelName: recovered!.model_name,
                  modelBackend: recovered!.model_backend,
                  generationMode: recovered!.generation_mode,
                  durationMs: recovered!.duration_ms,
                }
              : item,
          ),
        );
        notice.warning("实时连接中断，已从服务端恢复最终答案");
      } else {
        notice.error(text);
      }
      setMessages((current) =>
        current.map((item) =>
          item.id === assistantId
            ? recovered?.answer
              ? item
              : { ...item, content: item.content || text, status: "failed" }
            : item,
        ),
      );
    } finally {
      abortRef.current = null;
    }
  }

  function toggleDocument(document: KbDocument) {
    setSelectedDocumentIds((current) =>
      current.includes(document.id)
        ? current.filter((id) => id !== document.id)
        : [...current, document.id],
    );
  }

  function resetConversation() {
    abortRef.current?.abort();
    setMessages([]);
    const next = crypto.randomUUID();
    setSessionId(next);
  }

  return (
    <div className="chat-layout">
      {contextHolder}
      <aside className="scope-panel">
        <Card variant="borderless" className="scope-card">
          <div className="section-heading">
            <div>
              <Typography.Text className="eyebrow">KNOWLEDGE SCOPE</Typography.Text>
              <Typography.Title level={4}>问答范围</Typography.Title>
            </div>
            <Tag color={allReady ? "success" : "warning"} bordered={false}>
              {allReady ? "已就绪" : "待配置"}
            </Tag>
          </div>
          <Typography.Text type="secondary">选择知识库</Typography.Text>
          <Select
            mode="multiple"
            className="full-width scope-select"
            placeholder="选择一个或多个知识库"
            value={selectedKbIds}
            onChange={(values) => {
              setSelectedKbIds(values);
              setSelectedDocumentIds([]);
            }}
            optionFilterProp="label"
            options={availableKbs.map((kb) => ({
              value: kb.id,
              label: `${kb.is_temporary ? "临时 · " : ""}${kb.name}`,
              title: kb.description,
            }))}
          />
          <div className="scope-summary">
            <span>{selectedKbs.length} 个知识库</span>
            <span>{selectedDocumentCount} 份文档</span>
          </div>
          <Divider />
          <Typography.Text type="secondary">限定文档（可选）</Typography.Text>
          {documents.isLoading ? (
            <Spin size="small" />
          ) : readyDocuments.length ? (
            <div className="document-scope-list">
              {readyDocuments.map((document) => (
                <div
                  key={document.id}
                  className={`document-scope-item ${
                    selectedDocumentIds.includes(document.id) ? "selected" : ""
                  }`}
                  onClick={() => toggleDocument(document)}
                >
                  <Checkbox checked={selectedDocumentIds.includes(document.id)} />
                  <FileTextOutlined />
                  <Tooltip title={document.filename}>
                    <span>{document.filename}</span>
                  </Tooltip>
                </div>
              ))}
              {selectedDocumentIds.length > 0 && (
                <Button type="link" size="small" onClick={() => setSelectedDocumentIds([])}>
                  使用全部文档
                </Button>
              )}
            </div>
          ) : (
            <Empty image={Empty.PRESENTED_IMAGE_SIMPLE} description="暂无已完成解析的文档" />
          )}
        </Card>

        <Card variant="borderless" className="scope-card upload-card">
          <div className="section-heading compact">
            <div>
              <Typography.Text className="eyebrow">TEMPORARY CONTEXT</Typography.Text>
              <Typography.Title level={5}>只问这批文件</Typography.Title>
            </div>
            <CloudUploadOutlined className="accent-icon" />
          </div>
          <Upload.Dragger
            multiple
            beforeUpload={() => false}
            fileList={uploadFiles}
            onChange={({ fileList }) => setUploadFiles(fileList)}
            accept=".pdf,.docx,.txt,.md,.markdown,.html,.htm,.csv,.xlsx"
            showUploadList={{ showPreviewIcon: false }}
          >
            <p className="ant-upload-drag-icon">
              <CloudUploadOutlined />
            </p>
            <p className="ant-upload-text">批量拖入办公文档</p>
            <p className="ant-upload-hint">PDF / DOCX / TXT / Markdown / HTML / CSV / XLSX</p>
          </Upload.Dragger>
          <Button
            type="primary"
            block
            className="upload-button"
            icon={<CloudUploadOutlined />}
            loading={uploadMutation.isPending}
            disabled={!uploadFiles.length}
            onClick={() => {
              const files = uploadFiles.flatMap((item) =>
                item.originFileObj ? [item.originFileObj as File] : [],
              );
              uploadMutation.mutate(files);
            }}
          >
            上传并建立临时索引
          </Button>
          {temporaryProgress && (
            <div className="upload-progress">
              <Space className="progress-copy">
                <span>{temporaryProgress.label}</span>
                <Typography.Text type="secondary">{temporaryProgress.stage}</Typography.Text>
              </Space>
              <Progress
                percent={temporaryProgress.progress}
                size="small"
                status={temporaryProgress.progress === 100 ? "success" : "active"}
              />
            </div>
          )}
        </Card>
      </aside>

      <main className="conversation-panel">
        <div className="conversation-toolbar">
          <div>
            <Typography.Title level={3}>文档问答</Typography.Title>
            <Typography.Text type="secondary">
              跨多份文档检索、比较并保留可回溯引用
            </Typography.Text>
          </div>
          <Space>
            <Tag bordered={false}>{sessionId.slice(0, 8)}</Tag>
            <Button size="small" icon={<DeleteOutlined />} onClick={resetConversation}>
              新会话
            </Button>
          </Space>
        </div>

        {!allReady && (
          <Alert
            type="warning"
            showIcon
            icon={<WarningOutlined />}
            message="请选择已有激活索引的知识库，或在左侧上传临时附件。"
            className="inline-alert"
          />
        )}

        <div className="message-list">
          {historyQuery.isLoading ? (
            <div className="empty-conversation">
              <Spin />
              <Typography.Text type="secondary">正在恢复对话历史…</Typography.Text>
            </div>
          ) : !messages.length ? (
            <div className="empty-conversation">
              <div className="hero-orbit">
                <div className="hero-core">RAG</div>
              </div>
              <Typography.Title level={2}>从文档证据出发，而不是凭记忆回答</Typography.Title>
              <Typography.Paragraph type="secondary">
                选择知识库后直接提问。每个结论都会连接到原文块，并展示检索与生成阶段。
              </Typography.Paragraph>
              <div className="starter-grid">
                {starters.map((starter) => (
                  <button key={starter} className="starter" onClick={() => void sendMessage(starter)}>
                    <span>{starter}</span>
                    <SendOutlined />
                  </button>
                ))}
              </div>
            </div>
          ) : (
            messages.map((item) =>
              item.role === "user" ? (
                <div className="message-row user" key={item.id}>
                  <div className="user-bubble">{item.content}</div>
                </div>
              ) : (
                <div className="message-row assistant" key={item.id}>
                  <div className="assistant-avatar">R</div>
                  <div className="assistant-body">
                    <div className="assistant-meta">
                      <strong>知识引擎</strong>
                      {item.generationMode === "llm" ? (
                        <Tag color="geekblue" icon={<RobotOutlined />}>
                          LLM 回复
                        </Tag>
                      ) : (
                        <Tag color="cyan" icon={<ExperimentOutlined />}>
                          本地摘要
                        </Tag>
                      )}
                      {item.modelName && (
                        <Tooltip title={`模型后端：${item.modelBackend ?? "extractive"}`}>
                          <span className="model-name">{item.modelName}</span>
                        </Tooltip>
                      )}
                      <RouteBadge stages={item.stages} />
                      {item.status === "streaming" && <Tag color="processing">生成中</Tag>}
                      {item.status === "done" && (
                        <Tag color="success" icon={<CheckCircleOutlined />}>
                          已完成
                        </Tag>
                      )}
                      {item.status === "failed" && <Tag color="error">执行失败</Tag>}
                      {item.durationMs != null && item.status === "done" && (
                        <span className="answer-duration">
                          <ClockCircleOutlined /> {formatDuration(item.durationMs)}
                        </span>
                      )}
                    </div>
                    <div className="answer-text markdown-body">
                      {item.content ? (
                        <ReactMarkdown remarkPlugins={[remarkGfm]}>{item.content}</ReactMarkdown>
                      ) : (
                        <span className="typing-indicator">正在检索证据…</span>
                      )}
                    </div>
                    {Boolean(item.citations?.length) && (
                      <Collapse
                        className="citation-panel"
                        items={[
                          {
                            key: "citations",
                            label: `引用来源 · ${item.citations?.length}`,
                            children: (
                              <div className="citation-list">
                                {item.citations?.map((citation) => (
                                  <div className="citation-card" key={citation.chunk_id}>
                                    <div className="citation-head">
                                      <Tag color="cyan">[{citation.index}]</Tag>
                                      <strong>{citation.document_name}</strong>
                                      {citation.page && <span>第 {citation.page} 页</span>}
                                      <span className="score">
                                        {Math.round(citation.score * 100)}%
                                      </span>
                                    </div>
                                    {citation.section && (
                                      <Typography.Text type="secondary">
                                        {citation.section}
                                      </Typography.Text>
                                    )}
                                    <blockquote>{citation.quote}</blockquote>
                                  </div>
                                ))}
                              </div>
                            ),
                          },
                        ]}
                      />
                    )}
                    <div className="answer-actions">
                      {Boolean(item.stages?.length) && (
                        <Collapse
                          ghost
                          size="small"
                          items={[
                            {
                              key: "trace",
                              label: "运行轨迹",
                              children: <RunTrace stages={item.stages ?? []} />,
                            },
                          ]}
                        />
                      )}
                      {item.runId && item.status === "done" && (
                        <Button
                          size="small"
                          type="text"
                          onClick={async () => {
                            await submitFeedback({
                              run_id: item.runId,
                              reason: "用户标记回答不准确",
                            });
                            notice.success("反馈已记录");
                          }}
                        >
                          反馈回答问题
                        </Button>
                      )}
                    </div>
                  </div>
                </div>
              ),
            )
          )}
          <div ref={bottomRef} />
        </div>

        <div className="composer">
          <Input.TextArea
            value={question}
            onChange={(event) => setQuestion(event.target.value)}
            onPressEnter={(event) => {
              if (!event.shiftKey) {
                event.preventDefault();
                void sendMessage();
              }
            }}
            autoSize={{ minRows: 1, maxRows: 6 }}
            placeholder="向所选文档提问，Shift + Enter 换行"
            disabled={!allReady || isStreaming}
          />
          {abortRef.current ? (
            <Button
              danger
              type="primary"
              icon={<StopOutlined />}
              onClick={() => abortRef.current?.abort()}
            >
              停止
            </Button>
          ) : (
            <Button
              type="primary"
              icon={<SendOutlined />}
              disabled={isStreaming}
              onClick={() => void sendMessage()}
            >
              发送
            </Button>
          )}
        </div>
        <Typography.Text type="secondary" className="composer-note">
          回答仅基于当前授权范围内的文档；无法确认时会明确说明证据不足。
        </Typography.Text>
      </main>
    </div>
  );
}

function formatDuration(milliseconds: number) {
  if (milliseconds < 1000) return `${milliseconds} ms`;
  if (milliseconds < 60_000) return `${(milliseconds / 1000).toFixed(1)} 秒`;
  return `${Math.floor(milliseconds / 60_000)} 分 ${Math.round(
    (milliseconds % 60_000) / 1000,
  )} 秒`;
}
