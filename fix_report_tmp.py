from pathlib import Path

from docx import Document
from docx.shared import Cm, Pt
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_LINE_SPACING
from docx.oxml.ns import qn


path = next(Path("reports/report").glob("TinyHttpd_*.docx"))
doc = Document(str(path))

BODY_FONT = "宋体"
EN_FONT = "Times New Roman"


def style_body(paragraph):
    paragraph.alignment = WD_ALIGN_PARAGRAPH.LEFT
    fmt = paragraph.paragraph_format
    fmt.first_line_indent = Cm(0.74)
    fmt.space_before = Pt(0)
    fmt.space_after = Pt(0)
    fmt.line_spacing_rule = WD_LINE_SPACING.EXACTLY
    fmt.line_spacing = Pt(20)
    for run in paragraph.runs:
        run.font.name = EN_FONT
        run.font.size = Pt(10.5)
        run._element.rPr.rFonts.set(qn("w:eastAsia"), BODY_FONT)
        run._element.rPr.rFonts.set(qn("w:ascii"), EN_FONT)
        run._element.rPr.rFonts.set(qn("w:hAnsi"), EN_FONT)


module_text = (
    "模块划分方面，net 负责平台相关 socket 适配，core 负责服务器主流程和线程池，"
    "http 负责请求解析与响应构造，static 负责静态文件、安全路径检查和 MIME 识别，"
    "utils 负责配置与日志。这样的拆分让每个模块职责明确，便于答辩时沿着请求处理链路讲解代码。"
)
api_text = (
    "主要 API 包括 /api/status、/api/config、/api/files、/api/file-info、/api/sleep、"
    "/api/recent 和 /api/routes。它们分别用于展示服务器状态、配置读取、静态目录、"
    "文件安全解析、慢请求并发测试、最近请求记录和接口清单。"
)
test_text = (
    "综合测试结果表明，首页访问、静态文件返回、JSON API、目录穿越防护、方法限制和并发演示均能达到预期。"
    "项目当前更适合作为课程展示级服务器；若继续追求生产级高并发，应进一步引入 IOCP 或异步事件驱动模型。"
)

# 修复前一步因控制台编码造成的问号段落。
for paragraph in doc.paragraphs:
    text = paragraph.text.strip()
    if text.startswith("???????net") or text.startswith("模块划分方面"):
        paragraph.text = module_text
        style_body(paragraph)
    elif text.startswith("?? API") or text.startswith("主要 API"):
        paragraph.text = api_text
        style_body(paragraph)

# 若测试结论段尚未存在，则插入到“总结”前。
has_test_summary = any(par.text.strip().startswith("综合测试结果表明") for par in doc.paragraphs)
if not has_test_summary:
    for paragraph in doc.paragraphs:
        if paragraph.text.strip() == "总结":
            new_paragraph = paragraph.insert_paragraph_before(test_text)
            style_body(new_paragraph)
            break

doc.save(str(path))
print(path)
