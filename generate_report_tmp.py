from pathlib import Path

from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn


base_dir = Path("reports/report")
template = next(base_dir.glob("*.docx"))
out = base_dir / "TinyHttpd_大作业设计报告.docx"

doc = Document(str(template))

body = doc._body._element
sect_pr = body.sectPr
for child in list(body):
    if child is not sect_pr:
        body.remove(child)

section = doc.sections[0]
section.top_margin = Cm(2.5)
section.bottom_margin = Cm(2.2)
section.left_margin = Cm(2.7)
section.right_margin = Cm(2.7)

TITLE_FONT = "黑体"
BODY_FONT = "宋体"
EN_FONT = "Times New Roman"
ACCENT = RGBColor(31, 78, 121)


def set_run_font(run, chinese=BODY_FONT, english=EN_FONT, size=10.5, bold=False, color=None):
    run.font.name = english
    run._element.rPr.rFonts.set(qn("w:eastAsia"), chinese)
    run._element.rPr.rFonts.set(qn("w:ascii"), english)
    run._element.rPr.rFonts.set(qn("w:hAnsi"), english)
    run.font.size = Pt(size)
    run.bold = bold
    if color is not None:
        run.font.color.rgb = color


def set_para_format(p, align=WD_ALIGN_PARAGRAPH.JUSTIFY, first_line=True, before=0, after=0, line=20):
    fmt = p.paragraph_format
    fmt.alignment = align
    fmt.space_before = Pt(before)
    fmt.space_after = Pt(after)
    fmt.line_spacing_rule = WD_LINE_SPACING.EXACTLY
    fmt.line_spacing = Pt(line)
    fmt.first_line_indent = Cm(0.74) if first_line else Cm(0)


def add_para(
    text="",
    size=10.5,
    bold=False,
    align=WD_ALIGN_PARAGRAPH.JUSTIFY,
    first_line=True,
    before=0,
    after=0,
    line=20,
    color=None,
    chinese=BODY_FONT,
):
    p = doc.add_paragraph()
    set_para_format(p, align=align, first_line=first_line, before=before, after=after, line=line)
    r = p.add_run(text)
    set_run_font(r, chinese=chinese, size=size, bold=bold, color=color)
    return p


def add_heading(text, level=1):
    size = 14 if level == 1 else 12
    return add_para(
        text,
        size=size,
        bold=True,
        align=WD_ALIGN_PARAGRAPH.LEFT,
        first_line=False,
        before=8,
        after=2,
        line=22,
        color=ACCENT,
        chinese=TITLE_FONT,
    )


def set_cell_text(cell, text, bold=False, align=WD_ALIGN_PARAGRAPH.LEFT, size=9.5, fill=None):
    cell.text = ""
    if fill:
        tc_pr = cell._tc.get_or_add_tcPr()
        shd = OxmlElement("w:shd")
        shd.set(qn("w:fill"), fill)
        tc_pr.append(shd)
    cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
    p = cell.paragraphs[0]
    p.alignment = align
    p.paragraph_format.space_before = Pt(2)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.line_spacing = Pt(15)
    run = p.add_run(text)
    set_run_font(run, chinese=BODY_FONT, size=size, bold=bold)


def set_table_borders(table, color="B7C5D8"):
    borders = table._tbl.tblPr.first_child_found_in("w:tblBorders")
    if borders is None:
        borders = OxmlElement("w:tblBorders")
        table._tbl.tblPr.append(borders)
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        tag = "w:" + edge
        element = borders.find(qn(tag))
        if element is None:
            element = OxmlElement(tag)
            borders.append(element)
        element.set(qn("w:val"), "single")
        element.set(qn("w:sz"), "6")
        element.set(qn("w:space"), "0")
        element.set(qn("w:color"), color)


def add_table(title, headers, rows, widths=None):
    add_para(title, size=10.5, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, first_line=False, before=8, after=3, line=18)
    table = doc.add_table(rows=1, cols=len(headers))
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = True
    hdr = table.rows[0].cells
    for i, h in enumerate(headers):
        set_cell_text(hdr[i], h, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=9.5, fill="D9EAF7")
        if widths:
            hdr[i].width = Cm(widths[i])
    for row in rows:
        cells = table.add_row().cells
        for i, value in enumerate(row):
            align = WD_ALIGN_PARAGRAPH.CENTER if i == 0 or len(str(value)) <= 10 else WD_ALIGN_PARAGRAPH.LEFT
            set_cell_text(cells[i], str(value), align=align, size=9.5)
            if widths:
                cells[i].width = Cm(widths[i])
    set_table_borders(table)
    add_para("", first_line=False, line=6)
    return table


for _ in range(3):
    add_para("", first_line=False, line=18)
add_para("《高级语言程序设计大作业》", size=20, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, first_line=False, line=30, chinese=TITLE_FONT)
add_para("设计报告", size=20, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, first_line=False, line=30, chinese=TITLE_FONT)
add_para("", first_line=False, line=24)
add_para("题目：TinyHttpd 迷你 HTTP 服务器的设计与实现", size=15, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, first_line=False, line=26, chinese=TITLE_FONT)
for _ in range(4):
    add_para("", first_line=False, line=22)
for item in [
    "学  院：计算机科学与工程学院",
    "专  业：计算机类",
    "学生姓名：________",
    "学生学号：________",
    "指导教师：徐红云教授",
    "课程编号：045101571",
    "课程学分：2",
    "起止日期：2026.3.1~2026.6.30",
]:
    add_para(item, size=12, align=WD_ALIGN_PARAGRAPH.CENTER, first_line=False, line=24)
doc.add_page_break()

add_para("TinyHttpd 迷你 HTTP 服务器的设计与实现", size=16, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, first_line=False, before=4, after=8, line=28, chinese=TITLE_FONT)

add_heading("一、项目目的和意义")
for text in [
    "本项目围绕 C++ 网络编程课程要求，设计并实现一个能够独立运行的迷你 HTTP 服务器 TinyHttpd。与常见管理系统不同，本项目的核心对象不是业务数据的增删改查，而是服务器本身：程序需要监听 TCP 端口，接收浏览器请求，解析 HTTP 报文，构造响应内容，并把静态页面或 JSON 数据返回给客户端。通过这个过程，可以把课堂中的 socket 编程、线程并发、文件 I/O、字符串解析和工程组织能力串联成一个完整作品。",
    "项目定位为课程展示级服务器，不追求替代 Nginx、Apache 等生产环境软件，也不刻意堆砌复杂功能。最终目标是在约 1200 行核心 C++ 代码内完成一个结构清晰、功能可演示、边界可解释的服务器。这样既能保证答辩时有足够技术含量，也能避免因为范围过大导致实现不稳定。",
    "从学习意义看，TinyHttpd 能直观呈现浏览器访问网页背后的服务器工作流程。用户在地址栏输入 URL 后，服务器需要经历 accept、recv、解析、路由、读取文件、send 等步骤；这些细节平时被框架隐藏，而本项目将它们用 C++ 直接实现出来，有助于理解 Web 系统底层运行机制。",
]:
    add_para(text)

add_heading("二、项目内容与功能范围")
for text in [
    "TinyHttpd 采用 C++17 和 CMake 组织工程，Windows 下使用 WinSock2，Linux/Ubuntu 下使用 POSIX socket 进行最小兼容。服务器默认监听 8086 端口，静态资源根目录为 public，配置文件为 config/server.conf。项目包含三个前端展示页面：运行概览页、API 演示页和项目说明页，用来辅助展示服务器状态、接口返回和测试方式。",
    "服务器当前支持 GET 与 HEAD 请求，采用短连接模型，即一个连接处理一个请求，响应完成后关闭连接。功能上包括静态文件服务、MIME 类型识别、HTTP 请求解析、HTTP 响应构造、线程池并发处理、运行指标统计、最近请求记录、配置读取、控制台日志和基础错误响应。为了控制复杂度，本项目没有实现 HTTPS、WebSocket、keep-alive、POST 请求体解析、Range 请求和完整 HTTP/1.1 特性。",
]:
    add_para(text)

add_table("表1 TinyHttpd 主要模块职责", ["模块", "主要职责"], [
    ("net", "封装平台相关 socket 类型，Windows 下负责 WinSock 初始化，Linux 下保持空实现。"),
    ("core", "实现服务器启动、监听、accept 循环、线程池调度、连接处理和 API 分发。"),
    ("http", "解析 HTTP 请求行、请求头和查询参数，并构造状态码、响应头和响应体。"),
    ("static", "把 URL 路径映射为 public 下的本地文件，完成安全检查、读取文件和 MIME 识别。"),
    ("utils", "提供配置加载、日志输出等基础工具能力。"),
    ("public", "提供首页、API 演示页、说明页以及 CSS、JavaScript 静态资源。"),
], widths=[2.5, 12.5])

add_heading("三、总体设计与实现过程")
add_heading("3.1 架构设计", level=2)
for text in [
    "项目采用“主线程 accept + 固定线程池处理连接”的结构。主线程只负责创建监听 socket 并不断接受客户端连接，接受到的 client socket 会被封装为任务提交到线程池。工作线程负责读取 HTTP 请求、调用解析器、分发请求并发送响应。这个模型比单线程服务器更适合同时处理多个客户端，也比 IOCP、epoll 等高级模型更容易在课程项目中讲清楚。",
    "目录结构按职责拆分为 include/tinyhttpd 与 src 两部分，头文件和实现文件一一对应。main.cpp 只负责读取配置、初始化网络运行环境并启动 Server，避免把业务逻辑堆积在入口函数中。这样的组织方式让项目在展示时可以从入口、网络、核心流程、HTTP、静态文件、安全检查几个层次逐步展开。",
]:
    add_para(text)

add_heading("3.2 核心请求流程", level=2)
add_para("一次完整请求的流程可以概括为：main() 读取配置并创建 Server；Server::start() 调用 setupListeningSocket() 完成 socket、bind、listen；acceptLoop() 接收连接并提交线程池；handleClient() 设置超时、读取请求并调用 parseHttpRequest()；dispatch() 判断路径属于 API 还是静态文件；handleApi() 或 StaticFileHandler::serve() 生成响应；最后 HttpResponse::toString() 序列化响应并由 sendAll() 写回客户端。")
add_para("当浏览器访问 http://127.0.0.1:8086/ 时，请求路径为“/”。静态文件模块会在 resolvePath() 中把它映射为 /index.html，随后定位到 public/index.html 并返回 HTML 页面。若访问 /api/status，则 dispatch() 会识别出 /api/ 前缀，转入 API 分支，返回服务器运行状态 JSON。")

add_heading("3.3 API 与展示页面", level=2)
add_para("为了避免项目看起来过于“骨感”，服务器不仅返回静态首页，还提供多组 GET API 用于展示自身能力。首页通过 JavaScript 定时请求 /api/status 和 /api/recent，实时显示运行时长、线程数、请求总数、活跃连接、峰值并发、等待任务和最近请求。playground.html 则提供按钮式接口演示，便于答辩时快速触发不同路径。")
add_table("表2 主要 API 说明", ["接口", "作用"], [
    ("/api/status", "返回服务器运行状态、线程池指标、请求总数、活跃连接和峰值并发。"),
    ("/api/config", "返回当前读取到的 host、port、document_root、thread_count 等配置。"),
    ("/api/files", "列出 public 静态目录下的文件、目录、大小和 MIME 类型。"),
    ("/api/file-info?path=/index.html", "展示某个请求路径解析后的实际文件、安全边界和文件属性。"),
    ("/api/sleep?ms=1200", "模拟慢请求，用于观察线程池并发和任务排队情况。"),
    ("/api/recent", "返回最近请求记录，包括客户端、方法、路径、状态码和耗时。"),
], widths=[5.0, 10.0])

add_heading("3.4 并发、配置与跨平台处理", level=2)
for text in [
    "并发方面，项目实现了一个固定线程池。线程池维护任务队列、worker 数量、等待任务数和已完成任务数。默认配置 thread_count=32，表示同一时间最多约 32 个请求由 worker 并行处理；超过 worker 数的连接任务会先进入队列等待。listen_backlog=512 则用于控制系统层面等待 accept 的连接队列长度。",
    "配置方面，Config::loadFromFile() 从 server.conf 读取端口、文档根目录、线程数、请求头限制、超时时间和 backlog。这样答辩时可以说明服务器不是把关键参数写死在代码里，而是通过配置文件调整运行行为。部署到 Ubuntu 时，项目通过 socket_types.h 统一 Windows 的 SOCKET 与 Linux 的 int socket，并对 closesocket/close、超时参数和 WinSock 初始化进行条件编译，实现了最小跨平台兼容。",
]:
    add_para(text)

add_heading("3.5 基础安全防护", level=2)
for text in [
    "本项目的安全目标是完成课程项目所需的基础防护，而不是实现完整 Web 安全体系。静态文件访问中，urlDecode() 会先对 URL 编码进行解码，resolvePath() 将请求路径拼接到 public 根目录，safeWeaklyCanonical() 规范化路径，isInsideRoot() 再判断最终路径是否仍位于 public 内部。如果用户尝试访问 /%2e%2e/main.cpp 这类目录穿越路径，服务器会返回 403 Forbidden。",
    "请求处理层还包含请求头大小限制、socket 读写超时和方法限制。max_header_size 默认 8192 字节，超过限制会返回 400 Bad Request；request_timeout_ms 默认 5000 毫秒，用来避免连接长时间占用 worker；dispatch() 只允许 GET 和 HEAD，对 POST 等方法返回 405 Method Not Allowed。",
]:
    add_para(text)

add_heading("四、运行测试与结果分析")
for text in [
    "项目在本地 Windows 环境下通过 CMake 构建，运行命令为 .\\build\\TinyHttpd.exe config\\server.conf。服务器启动后输出 TinyHttpd started at http://localhost:8086 with 32 worker threads，说明监听端口和线程池创建成功。浏览器访问 http://127.0.0.1:8086/ 可以正常进入首页，访问 /playground.html 和 /docs.html 可以进入 API 演示页与说明页。",
    "功能测试覆盖了状态接口、配置接口、文件列表接口、文件信息接口、请求头接口、路由列表接口和延迟接口。错误测试中，访问不存在的文件返回 404 Not Found，使用 POST 请求访问 /api/status 返回 405 Method Not Allowed，访问编码后的上级目录路径返回 403 Forbidden。并发测试主要使用 /api/sleep?ms=1200 或 /api/sleep?ms=3000，因为普通静态页面请求处理过快，active_connections 作为瞬时值往往只显示 1；慢请求可以更清楚地观察 peak_active_connections、pending_tasks 和 completed_tasks 的变化。",
    "从结果看，TinyHttpd 能够稳定完成课程展示所需的服务器功能：浏览器页面可访问，API 能返回动态 JSON，线程池可以处理多个慢请求，日志能记录请求路径、状态码和耗时，安全边界也能对异常路径给出明确响应。项目的限制也比较清晰：当前采用阻塞 socket 加线程池，适合课程演示和中小规模短连接，不适合直接作为生产级高并发服务器。如果要继续提升并发能力，应考虑 IOCP 或异步事件驱动模型。",
]:
    add_para(text)

add_table("表3 项目测试结果概览", ["测试项", "预期结果", "实际结论"], [
    ("首页访问", "返回 public/index.html 并展示运行概览", "通过"),
    ("API 状态查询", "返回运行状态、线程池和请求统计 JSON", "通过"),
    ("静态文件服务", "正确返回 HTML、CSS、JS 等资源并识别 MIME", "通过"),
    ("目录穿越防护", "越界路径返回 403 Forbidden", "通过"),
    ("方法限制", "POST 等非支持方法返回 405", "通过"),
    ("并发演示", "慢请求下峰值并发和任务统计发生变化", "通过"),
], widths=[4.0, 8.0, 3.0])

add_heading("总结")
for text in [
    "TinyHttpd 最终完成了一个结构完整、边界清晰的 C++ 迷你 HTTP 服务器。项目虽然规模不大，但覆盖了网络监听、HTTP 报文解析、响应构造、静态文件访问、API 分发、线程池并发、配置读取、日志记录、运行指标和基础安全防护等多个知识点。它不是一个以页面数量取胜的管理系统，而是一个能够直接说明 Web 服务器底层工作机制的课程项目。",
    "在实现过程中，比较关键的收获是学会控制项目范围。最初可以扩展的方向很多，例如 keep-alive、POST、复杂路由和更高并发模型，但这些功能会明显增加调试成本。最终选择精简线程池版后，项目更容易稳定完成，也更便于在 10 分钟答辩中讲清楚“请求从进入服务器到返回浏览器”的完整路径。",
    "后续如果继续完善，可以从三个方向推进：一是增加更规范的单元测试和压测记录；二是补充 POST 请求体解析、简单路由表和更多 HTTP 状态处理；三是在 Windows 平台研究 IOCP 或在 Linux 平台研究 epoll，将当前阻塞线程池模型升级为更高性能的异步 I/O 模型。总体而言，本项目达到了课程大作业对工程实现、运行演示和技术说明的要求。",
]:
    add_para(text)

add_para("", first_line=False, line=10)
teacher_table = doc.add_table(rows=3, cols=2)
teacher_table.alignment = WD_TABLE_ALIGNMENT.CENTER
teacher_table.autofit = False
for i, label in enumerate(["教\n师\n评\n语", "成\n绩\n评\n定", "备\n注"]):
    cells = teacher_table.rows[i].cells
    set_cell_text(cells[0], label, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=10.5, fill="EEF3F8")
    set_cell_text(cells[1], "", size=10.5)
    cells[0].width = Cm(2.2)
    cells[1].width = Cm(13.2)
p = teacher_table.rows[0].cells[1].paragraphs[0]
p.alignment = WD_ALIGN_PARAGRAPH.RIGHT
p.add_run("\n\n\n\n\n教师签名：               日期：2026年6月20日")
for run in p.runs:
    set_run_font(run, chinese=BODY_FONT, size=10.5)
set_table_borders(teacher_table, color="666666")

for p in doc.paragraphs:
    for r in p.runs:
        if r.text:
            if r.font.size is None:
                r.font.size = Pt(10.5)
            r._element.rPr.rFonts.set(qn("w:eastAsia"), BODY_FONT if not r.bold else TITLE_FONT)
            r._element.rPr.rFonts.set(qn("w:ascii"), EN_FONT)
            r._element.rPr.rFonts.set(qn("w:hAnsi"), EN_FONT)

doc.save(str(out))
print(out)
