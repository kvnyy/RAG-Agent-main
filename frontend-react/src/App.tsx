import {
  DatabaseOutlined,
  MenuFoldOutlined,
  MenuUnfoldOutlined,
  MessageOutlined,
  SettingOutlined,
} from "@ant-design/icons";
import { QueryClient, QueryClientProvider, useQuery } from "@tanstack/react-query";
import { Avatar, Button, Layout, Menu, Space, Spin, Tag, Typography } from "antd";
import { useEffect, useState } from "react";
import { HashRouter, Navigate, Route, Routes, useLocation, useNavigate } from "react-router-dom";
import { getCapabilities, getSession } from "./api/client";
import { ChatPage } from "./pages/ChatPage";
import { ConfigPage } from "./pages/ConfigPage";
import { KnowledgePage } from "./pages/KnowledgePage";
import { ProjectsPage } from "./pages/ProjectsPage";
import { ProjectPage } from "./pages/ProjectPage";

const { Header, Sider, Content } = Layout;
const queryClient = new QueryClient({
  defaultOptions: {
    queries: {
      staleTime: 10_000,
      retry: 1,
      refetchOnWindowFocus: false,
    },
  },
});

const navItems = [
  { key: "/projects", icon: <DatabaseOutlined />, label: "代码项目" },
  { key: "/chat", icon: <MessageOutlined />, label: "问答" },
  { key: "/knowledge", icon: <DatabaseOutlined />, label: "知识库" },
  { key: "/config", icon: <SettingOutlined />, label: "配置管理" },
];

function AppFrame() {
  const navigate = useNavigate();
  const location = useLocation();
  const [collapsed, setCollapsed] = useState(false);
  const session = useQuery({ queryKey: ["session"], queryFn: getSession, retry: 1 });
  const capabilities = useQuery({
    queryKey: ["capabilities"],
    queryFn: getCapabilities,
    enabled: session.isSuccess,
  });

  useEffect(() => {
    if (session.isSuccess && location.pathname === "/") {
      navigate("/chat", { replace: true });
    }
  }, [location.pathname, navigate, session.isSuccess]);

  if (session.isLoading) {
    return (
      <div className="center-screen">
        <Spin size="large" />
        <Typography.Text type="secondary">正在连接知识引擎…</Typography.Text>
      </div>
    );
  }

  if (session.isError) {
    return (
      <div className="login-screen">
        <div className="login-card">
          <div className="brand-mark">R</div>
          <Typography.Title level={2}>知识引擎</Typography.Title>
          <Typography.Paragraph type="secondary">
            使用企业统一身份进入可配置 RAG 文档问答平台。
          </Typography.Paragraph>
          <Button type="primary" size="large" block href="/api/v1/auth/login">
            企业 SSO 登录
          </Button>
        </div>
      </div>
    );
  }

  const currentSession = session.data!;

  return (
    <Layout className="app-shell">
      <Sider
        width={228}
        breakpoint="lg"
        collapsedWidth={76}
        collapsed={collapsed}
        onCollapse={setCollapsed}
        collapsible
        trigger={null}
        className="app-sider"
      >
        <div className={`brand ${collapsed ? "collapsed" : ""}`}>
          <div className="brand-mark small">R</div>
          {!collapsed && (
            <div className="brand-copy">
              <strong>知识引擎</strong>
              <span>Configurable RAG</span>
            </div>
          )}
        </div>
        <Menu
          theme="dark"
          mode="inline"
          selectedKeys={[location.pathname.startsWith("/projects") ? "/projects" : location.pathname]}
          items={navItems}
          onClick={({ key }) => navigate(key)}
        />
        <div className={`sider-footer ${collapsed ? "collapsed" : ""}`}>
          <div className="status-dot" />
          {!collapsed && (
            <span>
              {capabilities.data?.vector_backend ?? "连接中"} /{" "}
              {capabilities.data?.chat_backend ?? "模型"}
            </span>
          )}
        </div>
      </Sider>
      <Layout>
        <Header className="app-header">
          <Space>
            <Button
              type="text"
              aria-label={collapsed ? "展开侧边栏" : "收起侧边栏"}
              icon={collapsed ? <MenuUnfoldOutlined /> : <MenuFoldOutlined />}
              onClick={() => setCollapsed((value) => !value)}
            />
            <div>
              <Typography.Text strong className="header-title">
                通用文档知识平台
              </Typography.Text>
              <Tag color="cyan" variant="filled">
                {currentSession.workspace_id}
              </Tag>
            </div>
          </Space>
          <Space>
            <Tag bordered={false} color={currentSession.auth_mode === "dev" ? "orange" : "green"}>
              {currentSession.auth_mode === "dev" ? "本地开发身份" : "企业 SSO"}
            </Tag>
            <Avatar>{currentSession.display_name?.slice(0, 1) || currentSession.user_id.slice(0, 1)}</Avatar>
            <div className="user-copy">
              <strong>{currentSession.display_name || currentSession.user_id}</strong>
              <span>{currentSession.role}</span>
            </div>
          </Space>
        </Header>
        <Content className="app-content">
          <Routes>
            <Route path="/projects" element={<ProjectsPage />} />
            <Route path="/projects/:id" element={<ProjectPage />} />
            <Route path="/chat" element={<ChatPage />} />
            <Route path="/knowledge" element={<KnowledgePage />} />
            <Route path="/config" element={<ConfigPage />} />
            <Route path="*" element={<Navigate to="/chat" replace />} />
          </Routes>
        </Content>
      </Layout>
    </Layout>
  );
}

export function App() {
  return (
    <QueryClientProvider client={queryClient}>
      <HashRouter>
        <AppFrame />
      </HashRouter>
    </QueryClientProvider>
  );
}
