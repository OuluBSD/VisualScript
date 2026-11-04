#include <CtrlLib/CtrlLib.h>
#include <GridCtrl/GridCtrl.h>
#include <Form/Form.hpp>
#include <Form/Common/FormCommon.h>

using namespace Upp;

namespace Upp { extern bool NoMemoryLeaksCheck; }

static int checks = 0;
static int failures = 0;

static bool Report(bool ok, const char* what, const String& detail = "")
{
	checks++;
	if(ok) {
		printf("%-5s %s\n", "ok", what);
	} else {
		printf("%-5s %s\n     got: %s\n", "FAIL", what, detail.Begin());
		failures++;
	}
	return ok;
}

static String FindExamplesDir()
{
	Vector<String> candidates;
	candidates.Add(AppendFileName(GetCurrentDirectory(), "uppsrc/Form/Examples"));
	candidates.Add(AppendFileName(GetFileDirectory(GetExeFilePath()), "../uppsrc/Form/Examples"));
	candidates.Add(AppendFileName(GetFileDirectory(GetExeFilePath()), "../../uppsrc/Form/Examples"));
	candidates.Add(AppendFileName(GetFileDirectory(GetExeFilePath()), "../../../uppsrc/Form/Examples"));
	candidates.Add("/home/sblo/Dev/VisualScript/uppsrc/Form/Examples");

	for(const String& path : candidates) {
		String norm = NormalizePath(path);
		if(DirectoryExists(norm))
			return norm;
	}
	return "";
}

static void VerifySampleForm(const String& form_path)
{
	String file_title = GetFileTitle(form_path);
	printf("\n-- Sample Form Verification: %s\n", ~file_title);

	FormWindow fw;
	bool loaded = fw.Load(form_path);
	Report(loaded, Format("[%s] successfully parsed and loaded form XML", ~file_title));
	if(!loaded)
		return;

	Form& form = fw.GetForm();
	Array<FormLayout>& layouts = form.GetLayouts();
	Report(!layouts.IsEmpty(), Format("[%s] layout collection is non-empty (%d layouts)", ~file_title, layouts.GetCount()));
	if(layouts.IsEmpty())
		return;

	for(int l = 0; l < layouts.GetCount(); l++) {
		FormLayout& lay = layouts[l];
		String layout_name = lay.Get("Form.Name");
		if(layout_name.IsEmpty())
			layout_name = "Default";

		fw.PreviewChrome();
		bool layout_ok = fw.Layout(layout_name);
		Report(layout_ok, Format("[%s] Layout('%s') applied successfully", ~file_title, ~layout_name));
		if(!layout_ok)
			continue;

		Size sz = lay.GetFormSize();
		Report(sz.cx > 0 && sz.cy > 0, Format("[%s:%s] Form size is positive (%d x %d)", ~file_title, ~layout_name, sz.cx, sz.cy));

		int form_w = Ctrl::HorzLayoutZoom(sz.cx);
		int form_h = Ctrl::VertLayoutZoom(sz.cy);

		Array<FormObject>& objs = lay.GetObjects();
		ArrayMap<String, Ctrl>& ctrls = form.GetCtrls();

		int count = min(objs.GetCount(), ctrls.GetCount());
		Report(count == objs.GetCount(),
		       Format("[%s:%s] Ctrls instantiated match FormObjects (%d objs, %d ctrls)",
		              ~file_title, ~layout_name, objs.GetCount(), ctrls.GetCount()));

		int mismatches = 0;
		for(int i = 0; i < count; i++) {
			FormObject& obj = objs[i];
			Ctrl& c = ctrls[i];

			String var    = obj.Get("Variable");
			String anchor = obj.Get("Anchor");
			Rect   dr     = obj.GetRect();
			dword  ha     = obj.GetHAlign();
			dword  va     = obj.GetVAlign();

			int x  = dr.left,  cx = dr.Width();
			int y  = dr.top,   cy = dr.Height();
			int ml = x, mt = y;
			dword rha = ha, rva = va;

			if(!anchor.IsEmpty()) {
				if(anchor == "CENTER") {
					ml = x - (sz.cx - cx) / 2;
					mt = y - (sz.cy - cy) / 2;
					rha = Ctrl::CENTER; rva = Ctrl::CENTER;
				} else if(anchor == "BOTTOM_CENTER") {
					ml = x - (sz.cx - cx) / 2;
					mt = sz.cy - y - cy;
					rha = Ctrl::CENTER; rva = Ctrl::BOTTOM;
				} else if(anchor == "TOP_CENTER") {
					ml = x - (sz.cx - cx) / 2;
					mt = y;
					rha = Ctrl::CENTER; rva = Ctrl::TOP;
				} else if(anchor == "CENTER_LEFT") {
					ml = x;
					mt = y - (sz.cy - cy) / 2;
					rha = Ctrl::LEFT; rva = Ctrl::CENTER;
				} else if(anchor == "CENTER_RIGHT") {
					ml = sz.cx - x - cx;
					mt = y - (sz.cy - cy) / 2;
					rha = Ctrl::RIGHT; rva = Ctrl::CENTER;
				} else if(anchor == "BOTTOM_LEFT") {
					ml = x;
					mt = sz.cy - y - cy;
					rha = Ctrl::LEFT; rva = Ctrl::BOTTOM;
				} else if(anchor == "BOTTOM_RIGHT") {
					ml = sz.cx - x - cx;
					mt = sz.cy - y - cy;
					rha = Ctrl::RIGHT; rva = Ctrl::BOTTOM;
				} else if(anchor == "TOP_RIGHT") {
					ml = sz.cx - x - cx;
					mt = y;
					rha = Ctrl::RIGHT; rva = Ctrl::TOP;
				} else {
					ml = x; mt = y;
					rha = Ctrl::LEFT; rva = Ctrl::TOP;
				}
			}

			int zml = Ctrl::HorzLayoutZoom(ml), zcx = Ctrl::HorzLayoutZoom(cx);
			int zmt = Ctrl::VertLayoutZoom(mt),  zcy = Ctrl::VertLayoutZoom(cy);
			int zright_margin  = Ctrl::HorzLayoutZoom(sz.cx - x - cx);
			int zbottom_margin = Ctrl::VertLayoutZoom(sz.cy - y - cy);

			int ex_l, ex_r, ex_t, ex_b;
			{
				int pos = zml, size = zcx;
				switch(rha) {
				case Ctrl::CENTER: pos = (form_w - zcx) / 2 + zml; break;
				case Ctrl::RIGHT:  pos = form_w - (zml + zcx);     break;
				case Ctrl::SIZE:   size = form_w - (zml + zright_margin); break;
				}
				ex_l = pos; ex_r = pos + max(size, 0);
			}
			{
				int pos = zmt, size = zcy;
				switch(rva) {
				case Ctrl::CENTER: pos = (form_h - zcy) / 2 + zmt; break;
				case Ctrl::BOTTOM: pos = form_h - (zmt + zcy);     break;
				case Ctrl::SIZE:   size = form_h - (zmt + zbottom_margin); break;
				}
				ex_t = pos; ex_b = pos + max(size, 0);
			}

			Rect actual = c.GetRect();
			if(actual.left != ex_l || actual.top != ex_t || actual.right != ex_r || actual.bottom != ex_b) {
				mismatches++;
			}
		}

		Report(mismatches == 0,
		       Format("[%s:%s] all %d control rectangles match exact Lay1 zoom & anchor predictions",
		              ~file_title, ~layout_name, count),
		       Format("%d geometry mismatches found", mismatches));
	}
}

GUI_APP_MAIN
{
	printf("FormEditorCheck: headless verification of sample forms, anchors, and zoom geometries\n");

	String examples_dir = FindExamplesDir();
	Report(!examples_dir.IsEmpty(), "Form/Examples directory found", examples_dir);

	if(!examples_dir.IsEmpty()) {
		Vector<String> sample_files = {
			"HelloWorld.form",
			"Calc-Buttons.form",
			"FormTest.form",
			"ComplexFormTest.form",
			"TestTable.form",
			"TestDialog.form",
		};

		for(const String& name : sample_files) {
			String p = AppendFileName(examples_dir, name);
			if(FileExists(p))
				VerifySampleForm(p);
			else
				Report(false, Format("Sample file '%s' exists", ~name), p);
		}
	}

	printf("\n%s: %d check(s), %d failure(s)\n",
	       failures ? "FAILED" : "PASSED", checks, failures);

	NoMemoryLeaksCheck = true;
	SetExitCode(failures ? 1 : 0);
}
