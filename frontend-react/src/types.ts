export type Role = "platform_admin" | "workspace_admin" | "editor" | "viewer";

export interface SessionInfo {
  authenticated: boolean;
  auth_mode: string;
  workspace_id: string;
  user_id: string;
  display_name: string;
  role: Role;
  csrf_token: string;
}

export interface KnowledgeBase {
  id: string;
  workspace_id: string;
  name: string;
  description: string;
  is_temporary: boolean;
  expires_at: string | null;
  active_index_version_id: string | null;
  created_at: string;
  updated_at: string;
}

export interface KbDocument {
  id: string;
  workspace_id: string;
  kb_id: string;
  filename: string;
  mime_type: string;
  size_bytes: number;
  content_hash: string;
  status: "uploaded" | "parsing" | "chunking" | "ready" | "failed" | "deleted";
  current_version_id: string | null;
  error: string;
  metadata: Record<string, unknown>;
  created_at: string;
  updated_at: string;
}

export interface IngestionJob {
  id: string;
  workspace_id: string;
  kb_id: string;
  document_id: string;
  status: "queued" | "running" | "succeeded" | "failed" | "cancelled";
  progress: number;
  stage: string;
  error: string;
  created_at: string;
  updated_at: string;
}

export interface UploadItem {
  document: KbDocument;
  job: IngestionJob | null;
  duplicate: boolean;
}

export interface UploadBatch {
  knowledge_base_id: string;
  items: UploadItem[];
}

export interface TemporaryUploadBatch extends UploadBatch {
  expires_at: string;
}

export interface IndexVersion {
  id: string;
  workspace_id: string;
  kb_id: string;
  status: "building" | "ready" | "active" | "failed" | "superseded";
  profile_id: string;
  profile_snapshot: Record<string, unknown>;
  manifest: Record<string, unknown>;
  created_at: string;
  activated_at: string | null;
  error: string;
}

export interface Citation {
  index: number;
  chunk_id: string;
  document_id: string;
  document_version_id: string;
  document_name: string;
  page: number | null;
  section: string;
  quote: string;
  score: number;
}

export interface ChatRun {
  id: string;
  workspace_id: string;
  session_id: string;
  user_id: string;
  question: string;
  status: "queued" | "running" | "succeeded" | "failed" | "cancelled";
  config_snapshot_id: string;
  answer: string;
  citations: Citation[];
  error: string;
  created_at: string;
  completed_at: string | null;
  generation_mode: "llm" | "local";
  model_name: string;
  model_backend: string;
  duration_ms: number | null;
}

export interface RunEvent {
  id: number;
  event: string;
  data: Record<string, unknown>;
}

export interface ConfigProfile {
  id: string;
  workspace_id: string;
  profile_type: "model" | "index" | "retrieval" | "workflow" | "prompt" | "domain";
  name: string;
  version: number;
  status: string;
  config: Record<string, unknown>;
  is_active: boolean;
  secret_keys: string[];
  secret_values: Record<string, string>;
  created_at: string;
}

export interface Capabilities {
  plugins: Array<{
    name: string;
    version: string;
    contract_version: string;
    kind: string;
    description: string;
  }>;
  domains: string[];
  vector_backend: string;
  embedding_backend: string;
  chat_backend: string;
}
