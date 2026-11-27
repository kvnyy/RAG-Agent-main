import {
  ApartmentOutlined,
  CloudUploadOutlined,
  DatabaseOutlined,
  DeleteOutlined,
  HistoryOutlined,
  PlusOutlined,
  ReloadOutlined,
  RocketOutlined,
} from "@ant-design/icons";
import { useMutation, useQuery, useQueryClient } from "@tanstack/react-query";
import {
  Button,
  Card,
  Descriptions,
  Drawer,
  Empty,
  Form,
  Input,
  message,
  Modal,
  Popconfirm,
  Progress,
  Select,
  Space,
  Switch,
  Table,
  Tag,
  Tooltip,
  Typography,
  Upload,
} from "antd";
import type { ColumnsType } from "antd/es/table";
import dayjs from "dayjs";
import { useEffect, useMemo, useState } from "react";
import {
  activateIndex,
  buildIndex,
  createKnowledgeBase,
  deleteDocument,
  deleteKnowledgeBase,
  listDocuments,
  listIndexVersions,
  listKnowledgeBases,
  promoteTemporary,
  uploadDocuments,
} from "../api/client";
import type { IndexVersion, KbDocument, KnowledgeBase } from "../types";

const statusLabels: Record<string, { color: string; text: string }> = {
  uploaded: { color: "default", text: "待解析" },
  parsing: { color: "processing", text: "解析中" },
  chunking: { color: "processing", text: "切分中" },
  ready: { color: "success", text: "已就绪" },
  failed: { color: "error", text: "失败" },
  deleted: { color: "default", text: "已删除" },
};

const indexStatus: Record<string, { color: string; text: string }> = {
  building: { color: "processing", text: "构建中" },
  ready: { color: "cyan", text: "已就绪" },
  active: { color: "success", text: "使用中" },
  failed: { color: "error", text: "失败" },
  superseded: { color: "default", text: "历史版本" },
};

export function KnowledgePage() {
  const queryClient = useQueryClient();
  const [notice, contextHolder] = message.useMessage();
  const [selectedId, setSelectedId] = useState<string>();
  const [showTemporary, setShowTemporary] = useState(false);
  const [createOpen, setCreateOpen] = useState(false);
  const [versionsOpen, setVersionsOpen] = useState(false);
  const [uploadFiles, setUploadFiles] = useState<File[]>([]);
  const [createForm] = Form.useForm();

  const knowledgeBases = useQuery({
    queryKey: ["knowledge-bases"],
    queryFn: listKnowledgeBases,
    refetchInterval: 5000,
  });
  const visibleKbs = useMemo(
    () => (knowledgeBases.data ?? []).filter((item) => showTemporary || !item.is_temporary),
    [knowledgeBases.data, showTemporary],
  );
  const selected = visibleKbs.find((item) => item.id === selectedId) ?? visibleKbs[0];

  useEffect(() => {
    if (!selectedId && visibleKbs.length) setSelectedId(visibleKbs[0].id);
  }, [selectedId, visibleKbs]);

  const documents = useQuery({
    queryKey: ["kb-documents", selected?.id],
    queryFn: () => listDocuments(selected!.id),
    enabled: Boolean(selected?.id),
    refetchInterval: (query) =>
      (query.state.data ?? []).some((item) => ["parsing", "chunking", "uploaded"].includes(item.status))
        ? 1500
        : 8000,
  });
  const versions = useQuery({
    queryKey: ["index-versions", selected?.id],
    queryFn: () => listIndexVersions(selected!.id),
    enabled: Boolean(selected?.id),
    refetchInterval: (query) =>
      (query.state.data ?? []).some((item) => item.status === "building") ? 1200 : false,
  });

  const createMutation = useMutation({
    mutationFn: (values: { name: string; description?: string }) =>
      createKnowledgeBase(values.name, values.description ?? ""),
    onSuccess: async (kb) => {
      notice.success("知识库已创建");
      setCreateOpen(false);
      createForm.resetFields();
      setSelectedId(kb.id);
      await queryClient.invalidateQueries({ queryKey: ["knowledge-bases"] });
    },
    onError: (error: Error) => notice.error(error.message),
  });

  const uploadMutation = useMutation({
    mutationFn: () => uploadDocuments(selected!.id, uploadFiles),
    onSuccess: async (batch) => {
      notice.success(`已提交 ${batch.items.length} 份文档，正在解析`);
      setUploadFiles([]);
      await queryClient.invalidateQueries({ queryKey: ["kb-documents", selected!.id] });
    },
    onError: (error: Error) => notice.error(error.message),
  });

  const buildMutation = useMutation({
    mutationFn: () => buildIndex(selected!.id),
    onSuccess: async () => {
      notice.success("索引构建任务已提交");
      setVersionsOpen(true);
      await queryClient.invalidateQueries({ queryKey: ["index-versions", selected!.id] });
    },
    onError: (error: Error) => notice.error(error.message),
  });

  const activateMutation = useMutation({
    mutationFn: (versionId: string) => activateIndex(selected!.id, versionId),
    onSuccess: async () => {
      notice.success("索引版本已激活");
      await Promise.all([
        queryClient.invalidateQueries({ queryKey: ["index-versions", selected!.id] }),
        queryClient.invalidateQueries({ queryKey: ["knowledge-bases"] }),
      ]);
    },
    onError: (error: Error) => notice.error(error.message),
  });

  const documentColumns: ColumnsType<KbDocument> = [
    {
      title: "文档",
      dataIndex: "filename",
      render: (value: string, row) => (
        <div className="table-primary">
          <FileBadge name={value} />
          <div>
            <strong>{value}</strong>
            <span>{formatBytes(row.size_bytes)}</span>
          </div>
        </div>
      ),
    },
    {
      title: "状态",
      dataIndex: "status",
      width: 110,
      render: (value: string, row) => (
        <Tooltip title={row.error}>
          <Tag color={statusLabels[value]?.color}>
            {statusLabels[value]?.text ?? value}
          </Tag>
        </Tooltip>
      ),
    },
    {
      title: "版本",
      dataIndex: "current_version_id",
      width: 160,
      render: (value: string | null) => (
        <Typography.Text code>{value?.slice(-10) ?? "—"}</Typography.Text>
      ),
    },
    {
      title: "上传时间",
      dataIndex: "created_at",
      width: 180,
      render: (value: string) => dayjs(value).format("YYYY-MM-DD HH:mm"),
    },
    {
      title: "",
      width: 60,
      render: (_, row) => (
        <Popconfirm
          title="删除文档？"
          description="文档会立即从检索范围撤销，并在后续索引中清理。"
          onConfirm={async () => {
            await deleteDocument(selected!.id, row.id);
            notice.success("文档已撤销");
            await queryClient.invalidateQueries({ queryKey: ["kb-documents", selected!.id] });
          }}
        >
          <Button type="text" danger icon={<DeleteOutlined />} />
        </Popconfirm>
      ),
    },
  ];

  return (
    <div className="page-stack">
      {contextHolder}
      <div className="page-heading">
        <div>
          <Typography.Text className="eyebrow">KNOWLEDGE OPERATIONS</Typography.Text>
          <Typography.Title level={2}>知识库管理</Typography.Title>
          <Typography.Paragraph type="secondary">
            管理文档生命周期、不可变索引版本、激活切换与临时附件沉淀。
          </Typography.Paragraph>
        </div>
        <Space>
          <Switch
            checkedChildren="含临时"
            unCheckedChildren="正式库"
            checked={showTemporary}
            onChange={setShowTemporary}
          />
          <Button icon={<ReloadOutlined />} onClick={() => void knowledgeBases.refetch()}>
            刷新
          </Button>
          <Button type="primary" icon={<PlusOutlined />} onClick={() => setCreateOpen(true)}>
            新建知识库
          </Button>
        </Space>
      </div>

      <div className="knowledge-grid">
        <Card variant="borderless" className="kb-list-card">
          <div className="section-heading compact">
            <Typography.Title level={5}>知识库</Typography.Title>
            <Tag bordered={false}>{visibleKbs.length}</Tag>
          </div>
          <div className="kb-list">
            {visibleKbs.map((kb) => (
              <button
                key={kb.id}
                className={`kb-list-item ${selected?.id === kb.id ? "active" : ""}`}
                onClick={() => setSelectedId(kb.id)}
              >
                <div className="kb-icon">
                  <DatabaseOutlined />
                </div>
                <div className="kb-copy">
                  <strong>{kb.name}</strong>
                  <span>{kb.description || "暂无描述"}</span>
                </div>
                <div className="kb-state">
                  {kb.is_temporary ? (
                    <Tag color="orange" bordered={false}>
                      临时
                    </Tag>
                  ) : kb.active_index_version_id ? (
                    <span className="online-dot" />
                  ) : (
                    <span className="offline-dot" />
                  )}
                </div>
              </button>
            ))}
          </div>
        </Card>

        <Card variant="borderless" className="knowledge-detail">
          {selected ? (
            <>
              <div className="detail-heading">
                <div>
                  <Space align="center">
                    <Typography.Title level={3}>{selected.name}</Typography.Title>
                    {selected.active_index_version_id ? (
                      <Tag color="success">索引在线</Tag>
                    ) : (
                      <Tag color="warning">未建立索引</Tag>
                    )}
                  </Space>
                  <Typography.Paragraph type="secondary">
                    {selected.description || "暂无描述"}
                  </Typography.Paragraph>
                </div>
                <Space wrap>
                  {selected.is_temporary && (
                    <Button
                      icon={<RocketOutlined />}
                      onClick={() =>
                        Modal.confirm({
                          title: "沉淀为正式知识库",
                          content: (
                            <Input
                              id="promote-kb-name"
                              defaultValue={selected.name.replace("临时附件", "知识库")}
                              placeholder="正式知识库名称"
                            />
                          ),
                          onOk: async () => {
                            const input = document.getElementById("promote-kb-name") as HTMLInputElement;
                            const name = input?.value?.trim();
                            if (!name) throw new Error("请输入知识库名称");
                            await promoteTemporary(selected.id, name);
                            notice.success("临时附件已沉淀");
                            await queryClient.invalidateQueries({ queryKey: ["knowledge-bases"] });
                          },
                        })
                      }
                    >
                      沉淀为正式库
                    </Button>
                  )}
                  <Button icon={<HistoryOutlined />} onClick={() => setVersionsOpen(true)}>
                    索引版本
                  </Button>
                  <Button
                    type="primary"
                    icon={<ApartmentOutlined />}
                    onClick={() => buildMutation.mutate()}
                    loading={buildMutation.isPending}
                    disabled={
                      !(documents.data ?? []).some((item) => item.status === "ready")
                    }
                  >
                    构建新索引
                  </Button>
                  <Popconfirm
                    title="删除整个知识库？"
                    description="该操作会撤销知识库可见性，已有索引保留用于审计。"
                    onConfirm={async () => {
                      await deleteKnowledgeBase(selected.id);
                      notice.success("知识库已删除");
                      setSelectedId(undefined);
                      await queryClient.invalidateQueries({ queryKey: ["knowledge-bases"] });
                    }}
                  >
                    <Button danger type="text" icon={<DeleteOutlined />} />
                  </Popconfirm>
                </Space>
              </div>

              <Descriptions
                size="small"
                className="kb-facts"
                column={{ xs: 1, sm: 2, lg: 4 }}
                items={[
                  { key: "docs", label: "文档", children: documents.data?.length ?? 0 },
                  {
                    key: "ready",
                    label: "已就绪",
                    children: documents.data?.filter((item) => item.status === "ready").length ?? 0,
                  },
                  {
                    key: "index",
                    label: "索引版本",
                    children: versions.data?.length ?? 0,
                  },
                  {
                    key: "expires",
                    label: selected.is_temporary ? "到期时间" : "创建时间",
                    children: dayjs(selected.expires_at ?? selected.created_at).format(
                      "YYYY-MM-DD HH:mm",
                    ),
                  },
                ]}
              />

              <div className="upload-strip">
                <Upload
                  multiple
                  beforeUpload={(file) => {
                    setUploadFiles((current) => [...current, file]);
                    return false;
                  }}
                  showUploadList={false}
                  accept=".pdf,.docx,.txt,.md,.markdown,.html,.htm,.csv,.xlsx"
                >
                  <Button icon={<CloudUploadOutlined />}>选择文档</Button>
                </Upload>
                <Typography.Text type="secondary">
                  {uploadFiles.length
                    ? `已选择 ${uploadFiles.length} 份，共 ${formatBytes(
                        uploadFiles.reduce((sum, file) => sum + file.size, 0),
                      )}`
                    : "支持 PDF、Office、Markdown、HTML、CSV 等格式"}
                </Typography.Text>
                <Button
                  type="primary"
                  ghost
                  disabled={!uploadFiles.length}
                  loading={uploadMutation.isPending}
                  onClick={() => uploadMutation.mutate()}
                >
                  上传
                </Button>
              </div>

              <Table
                rowKey="id"
                columns={documentColumns}
                dataSource={documents.data ?? []}
                loading={documents.isLoading}
                pagination={false}
                locale={{ emptyText: <Empty description="尚未上传文档" /> }}
              />
            </>
          ) : (
            <Empty description="请选择或创建知识库" />
          )}
        </Card>
      </div>

      <Modal
        title="新建知识库"
        open={createOpen}
        confirmLoading={createMutation.isPending}
        onCancel={() => setCreateOpen(false)}
        onOk={() => createForm.submit()}
      >
        <Form form={createForm} layout="vertical" onFinish={createMutation.mutate}>
          <Form.Item
            name="name"
            label="名称"
            rules={[{ required: true, message: "请输入知识库名称" }]}
          >
            <Input placeholder="例如：产品与研发手册" maxLength={200} />
          </Form.Item>
          <Form.Item name="description" label="描述">
            <Input.TextArea rows={3} maxLength={2000} />
          </Form.Item>
        </Form>
      </Modal>

      <Drawer
        title="索引版本"
        width={760}
        open={versionsOpen}
        onClose={() => setVersionsOpen(false)}
      >
        {versions.data?.length ? (
          <div className="index-version-list">
            {versions.data.map((version) => (
              <IndexVersionCard
                key={version.id}
                version={version}
                active={selected?.active_index_version_id === version.id}
                onActivate={() => activateMutation.mutate(version.id)}
              />
            ))}
          </div>
        ) : (
          <Empty description="暂无索引版本" />
        )}
      </Drawer>
    </div>
  );
}

function IndexVersionCard({
  version,
  active,
  onActivate,
}: {
  version: IndexVersion;
  active: boolean;
  onActivate: () => void;
}) {
  return (
    <Card variant="outlined" className={`index-version ${active ? "active" : ""}`}>
      <div className="index-version-head">
        <div>
          <Space>
            <Typography.Text strong>{version.id.slice(-12)}</Typography.Text>
            <Tag color={indexStatus[version.status]?.color}>
              {indexStatus[version.status]?.text ?? version.status}
            </Tag>
            {active && <Tag color="green">当前</Tag>}
          </Space>
          <Typography.Text type="secondary" className="block">
            {dayjs(version.created_at).format("YYYY-MM-DD HH:mm:ss")}
          </Typography.Text>
        </div>
        <Button
          size="small"
          disabled={active || !["ready", "active"].includes(version.status)}
          onClick={onActivate}
        >
          激活
        </Button>
      </div>
      <div className="manifest-grid">
        <span>文本块</span>
        <strong>{String(version.manifest.chunk_count ?? "—")}</strong>
        <span>内容指纹</span>
        <Typography.Text code>
          {String(version.manifest.content_hash ?? "—").slice(0, 16)}
        </Typography.Text>
        <span>Embedding</span>
        <strong>{String(version.manifest.embedding_dimensions ?? "—")} 维</strong>
      </div>
      {version.status === "building" && <Progress percent={70} size="small" status="active" />}
      {version.error && <Typography.Text type="danger">{version.error}</Typography.Text>}
    </Card>
  );
}

function FileBadge({ name }: { name: string }) {
  const ext = name.split(".").pop()?.toUpperCase().slice(0, 4) ?? "DOC";
  return <div className="file-badge">{ext}</div>;
}

function formatBytes(bytes: number) {
  if (bytes < 1024) return `${bytes} B`;
  if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
  return `${(bytes / 1024 / 1024).toFixed(1)} MB`;
}
