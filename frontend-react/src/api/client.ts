import type {
  Capabilities,
  ChatRun,
  ConfigProfile,
  IndexVersion,
  IngestionJob,
  KbDocument,
  KnowledgeBase,
  RunEvent,
  SessionInfo,
  TemporaryUploadBatch,
  UploadBatch,
} from "../types";

const API_BASE = import.meta.env.VITE_API_BASE ?? "/api/v1";
let csrfToken = "";

export class ApiError extends Error {
  status: number;
  code: string;

  constructor(status: number, message: string, code = "request_failed") {
    super(message);
    this.status = status;
    this.code = code;
  }
}

export function setCsrfToken(value: string) {
  csrfToken = value;
}

export async function request<T>(path: string, init: RequestInit = {}): Promise<T> {
  const headers = new Headers(init.headers);
  if (!(init.body instanceof FormData) && init.body !== undefined) {
    headers.set("Content-Type", "application/json");
  }
  if (csrfToken && init.method && !["GET", "HEAD"].includes(init.method.toUpperCase())) {
    headers.set("X-CSRF-Token", csrfToken);
  }
  const response = await fetch(`${API_BASE}${path}`, {
    ...init,
    headers,
    credentials: "include",
  });
  if (!response.ok) {
    let message = `请求失败 (${response.status})`;
    let code = "request_failed";
    try {
      const payload = await response.json();
      message = payload.message ?? payload.detail ?? message;
      code = payload.code ?? code;
    } catch {
      // Preserve the status-based fallback for non-JSON responses.
    }
    throw new ApiError(response.status, message, code);
  }
  if (response.status === 204) {
    return undefined as T;
  }
  return response.json() as Promise<T>;
}

export async function getSession(): Promise<SessionInfo> {
  const session = await request<SessionInfo>("/auth/session");
  setCsrfToken(session.csrf_token);
  return session;
}

export function getCapabilities() {
  return request<Capabilities>("/capabilities");
}

export function listKnowledgeBases() {
  return request<KnowledgeBase[]>("/knowledge-bases");
}

export function createKnowledgeBase(name: string, description: string) {
  return request<KnowledgeBase>("/knowledge-bases", {
    method: "POST",
    body: JSON.stringify({ name, description }),
  });
}

export function deleteKnowledgeBase(id: string) {
  return request<void>(`/knowledge-bases/${id}`, { method: "DELETE" });
}

export function listDocuments(kbId: string) {
  return request<KbDocument[]>(`/knowledge-bases/${kbId}/documents`);
}

export async function uploadDocuments(kbId: string, files: File[]): Promise<UploadBatch> {
  const form = new FormData();
  files.forEach((file) => form.append("files", file));
  return request<UploadBatch>(`/knowledge-bases/${kbId}/documents`, {
    method: "POST",
    body: form,
  });
}

export async function uploadTemporary(files: File[]): Promise<TemporaryUploadBatch> {
  const form = new FormData();
  files.forEach((file) => form.append("files", file));
  return request<TemporaryUploadBatch>("/temporary-attachments", {
    method: "POST",
    body: form,
  });
}

export function getIngestionJob(jobId: string) {
  return request<IngestionJob>(`/ingestion-jobs/${jobId}`);
}

export function buildIndex(kbId: string) {
  return request<IndexVersion>(`/knowledge-bases/${kbId}/index-builds`, {
    method: "POST",
    body: JSON.stringify({ auto_activate: true }),
  });
}

export function listIndexVersions(kbId: string) {
  return request<IndexVersion[]>(`/knowledge-bases/${kbId}/index-versions`);
}

export function activateIndex(kbId: string, versionId: string) {
  return request<IndexVersion>(
    `/knowledge-bases/${kbId}/index-versions/${versionId}/activate`,
    { method: "POST" },
  );
}

export function deleteDocument(kbId: string, documentId: string) {
  return request<void>(`/knowledge-bases/${kbId}/documents/${documentId}`, {
    method: "DELETE",
  });
}

export function promoteTemporary(kbId: string, targetName: string) {
  return request<KnowledgeBase>("/temporary-attachments/promote", {
    method: "POST",
    body: JSON.stringify({ temporary_kb_id: kbId, target_name: targetName }),
  });
}

export function createChatRun(payload: {
  question: string;
  scope: {
    knowledge_base_ids: string[];
    document_ids: string[];
    temporary_knowledge_base_ids: string[];
  };
  session_id?: string;
  max_context_tokens?: number;
}) {
  return request<ChatRun>("/chat/runs", {
    method: "POST",
    body: JSON.stringify(payload),
  });
}

export function getChatRun(runId: string) {
  return request<ChatRun>(`/chat/runs/${runId}`);
}

export function listChatSessionRuns(sessionId: string) {
  return request<ChatRun[]>(`/chat/sessions/${encodeURIComponent(sessionId)}/runs?limit=100`);
}

export async function streamRunEvents(
  runId: string,
  onEvent: (event: RunEvent) => void,
  signal?: AbortSignal,
) {
  const response = await fetch(`${API_BASE}/chat/runs/${runId}/events`, {
    credentials: "include",
    signal,
  });
  if (!response.ok || !response.body) {
    throw new ApiError(response.status, `事件流连接失败 (${response.status})`);
  }
  const reader = response.body.getReader();
  const decoder = new TextDecoder();
  let buffer = "";
  while (true) {
    const { done, value } = await reader.read();
    if (done) break;
    buffer += decoder.decode(value, { stream: true });
    const blocks = buffer.split("\n\n");
    buffer = blocks.pop() ?? "";
    for (const block of blocks) {
      let id = 0;
      let event = "message";
      const dataLines: string[] = [];
      for (const line of block.split("\n")) {
        if (line.startsWith("id:")) id = Number(line.slice(3).trim());
        if (line.startsWith("event:")) event = line.slice(6).trim();
        if (line.startsWith("data:")) dataLines.push(line.slice(5).trim());
      }
      if (dataLines.length) {
        onEvent({ id, event, data: JSON.parse(dataLines.join("\n")) });
      }
    }
  }
}

export function submitFeedback(payload: {
  run_id?: string;
  citation_id?: string;
  reason: string;
  note?: string;
  expected_answer?: string;
}) {
  return request<{ id: string; status: string }>("/feedback", {
    method: "POST",
    body: JSON.stringify(payload),
  });
}

export function listConfigProfiles(type?: string) {
  const query = type ? `?profile_type=${encodeURIComponent(type)}` : "";
  return request<ConfigProfile[]>(`/config-profiles${query}`);
}

export function createConfigProfile(payload: {
  profile_type: ConfigProfile["profile_type"];
  name: string;
  config: Record<string, unknown>;
  secrets?: Record<string, string>;
  activate?: boolean;
}) {
  return request<ConfigProfile>("/config-profiles", {
    method: "POST",
    body: JSON.stringify(payload),
  });
}

export function updateConfigProfile(
  id: string,
  payload: {
    config: Record<string, unknown>;
    secrets?: Record<string, string>;
    activate?: boolean;
  },
) {
  return request<ConfigProfile>(`/config-profiles/${id}`, {
    method: "PUT",
    body: JSON.stringify(payload),
  });
}

export function activateConfigProfile(id: string) {
  return request<ConfigProfile>(`/config-profiles/${id}/activate`, { method: "POST" });
}

export function deleteConfigProfile(id: string) {
  return request<void>(`/config-profiles/${id}`, { method: "DELETE" });
}

export function validateConfigProfile(id: string) {
  return request<{ valid: boolean; profile_id: string; type: string }>(
    `/config-profiles/${id}/validate`,
    { method: "POST" },
  );
}
