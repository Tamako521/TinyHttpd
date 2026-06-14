from pathlib import Path

from docx import Document
from docx.shared import Cm, Pt
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_LINE_SPACING
from docx.oxml.ns import qn


path = next(Path("reports/report").glob("TinyHttpd_*.docx"))
doc = Document(str(path))

for table in list(doc.tables):
    table._element.getparent().remove(table._element)

BODY_FONT = "宋体"
EN_FONT = "Times New Roman"


def add_form_paragraph(text="", bold=False, before=0, after=0, line=22):
    paragraph = doc.add_paragraph()
    paragraph.alignment = WD_ALIGN_PARAGRAPH.LEFT
    fmt = paragraph.paragraph_format
    fmt.first_line_indent = Cm(0)
    fmt.space_before = Pt(before)
    fmt.space_after = Pt(after)
    fmt.line_spacing_rule = WD_LINE_SPACING.EXACTLY
    fmt.line_spacing = Pt(line)
    run = paragraph.add_run(text)
    run.bold = bold
    run.font.name = EN_FONT
    run.font.size = Pt(11 if bold else 10.5)
    run._element.rPr.rFonts.set(qn("w:eastAsia"), BODY_FONT)
    run._element.rPr.rFonts.set(qn("w:ascii"), EN_FONT)
    run._element.rPr.rFonts.set(qn("w:hAnsi"), EN_FONT)
    return paragraph


doc.add_page_break()
add_form_paragraph("教师评语", bold=True, before=12, line=24)
for _ in range(7):
    add_form_paragraph("________________________________________________________________________________", line=24)
sign = add_form_paragraph("教师签名：________________        日期：2026年6月20日", line=24)
sign.alignment = WD_ALIGN_PARAGRAPH.RIGHT
add_form_paragraph("", line=12)
add_form_paragraph("成绩评定", bold=True, before=8, line=24)
add_form_paragraph("________________________________________________________________________________", line=24)
add_form_paragraph("", line=12)
add_form_paragraph("备注", bold=True, before=8, line=24)
add_form_paragraph("________________________________________________________________________________", line=24)

doc.save(str(path))
print(path)
