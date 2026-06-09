const fields = {
  status: document.getElementById("server-status"),
  uptime: document.getElementById("uptime"),
  totalRequests: document.getElementById("total-requests"),
  activeConnections: document.getElementById("active-connections"),
  peakActiveConnections: document.getElementById("peak-active-connections"),
  pendingTasks: document.getElementById("pending-tasks"),
  completedTasks: document.getElementById("completed-tasks"),
  apiOutput: document.getElementById("api-output"),
  recentList: document.getElementById("recent-list"),
};

function setText(element, value) {
  if (element) {
    element.textContent = value;
  }
}

function formatSeconds(seconds) {
  if (seconds < 60) {
    return `${seconds}s`;
  }

  const minutes = Math.floor(seconds / 60);
  const rest = seconds % 60;
  return `${minutes}m ${rest}s`;
}

function showJson(target, data) {
  if (target) {
    target.textContent = JSON.stringify(data, null, 2);
  }
}

async function fetchJson(endpoint) {
  const response = await fetch(endpoint);
  const text = await response.text();

  if (!response.ok) {
    throw new Error(`HTTP ${response.status}\n${text}`);
  }

  return JSON.parse(text);
}

async function loadStatus() {
  try {
    const data = await fetchJson("/api/status");
    setText(fields.status, data.status || "--");
    setText(fields.uptime, formatSeconds(data.uptime_seconds || 0));
    setText(fields.totalRequests, data.total_requests ?? "--");
    setText(fields.activeConnections, data.active_connections ?? "--");
    setText(fields.peakActiveConnections, data.peak_active_connections ?? "--");
    setText(fields.pendingTasks, data.pending_tasks ?? "--");
    setText(fields.completedTasks, data.completed_tasks ?? "--");

    if (fields.apiOutput && fields.apiOutput.dataset.autoStatus === "true") {
      showJson(fields.apiOutput, data);
    }
  } catch (error) {
    setText(fields.status, "offline");
    setText(fields.uptime, "--");
    setText(fields.totalRequests, "--");
    setText(fields.activeConnections, "--");
    setText(fields.peakActiveConnections, "--");
    setText(fields.pendingTasks, "--");
    setText(fields.completedTasks, "--");
  }
}

async function loadRecent() {
  if (!fields.recentList) {
    return;
  }

  try {
    const data = await fetchJson("/api/recent");
    if (!data.recent || data.recent.length === 0) {
      fields.recentList.textContent = "暂无请求记录";
      return;
    }

    fields.recentList.innerHTML = data.recent.slice(0, 8).map((item) => {
      const statusClass = item.status >= 400 ? "bad" : "ok";
      return `
        <div class="recent-item">
          <span class="${statusClass}">${item.status}</span>
          <strong>${item.method}</strong>
          <code>${item.target}</code>
          <em>${item.duration_ms}ms</em>
        </div>
      `;
    }).join("");
  } catch (error) {
    fields.recentList.textContent = "最近请求加载失败";
  }
}

async function runEndpoint(endpoint) {
  if (!fields.apiOutput) {
    return;
  }

  fields.apiOutput.dataset.autoStatus = "false";
  fields.apiOutput.textContent = `GET ${endpoint}\n正在请求...`;

  try {
    const data = await fetchJson(endpoint);
    showJson(fields.apiOutput, data);
    loadStatus();
    loadRecent();
  } catch (error) {
    fields.apiOutput.textContent = `GET ${endpoint}\n${error.message}`;
  }
}

document.querySelectorAll("[data-endpoint]").forEach((button) => {
  button.addEventListener("click", () => runEndpoint(button.dataset.endpoint));
});

loadStatus();
loadRecent();
setInterval(loadStatus, 3000);
setInterval(loadRecent, 3000);
