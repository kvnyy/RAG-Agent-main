import React from "react";
import ReactDOM from "react-dom/client";
import { ConfigProvider } from "antd";
import zhCN from "antd/locale/zh_CN";
import "antd/dist/reset.css";
import "./styles.css";
import { App } from "./App";

ReactDOM.createRoot(document.getElementById("root")!).render(
  <React.StrictMode>
    <ConfigProvider
      locale={zhCN}
      theme={{
        token: {
          colorPrimary: "#0f766e",
          borderRadius: 10,
          colorBgLayout: "#f3f6f7",
          fontFamily:
            '"Inter", "PingFang SC", "Microsoft YaHei", system-ui, sans-serif',
        },
        components: {
          Layout: { headerBg: "#ffffff", siderBg: "#0b2526" },
          Menu: { darkItemBg: "#0b2526", darkItemSelectedBg: "#124e4a" },
        },
      }}
    >
      <App />
    </ConfigProvider>
  </React.StrictMode>,
);
