#include <Core/Core.h>
#include <Form/Common/FormCommon.h>
#include <Form/Common/XMLConfig.h>
#include <Form/Common/IniConfig.hpp>
#include <Form/Common/FormObject.hpp>
#include <Form/Common/FormLayout.hpp>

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

static void CheckXMLConfig()
{
	printf("\n-- XMLConfig: parameter storage, types, options, serialization\n");

	XMLConfig cfg("TestConfig");
	Report(cfg.Name == "TestConfig", "initial config name matches");
	Report(cfg.GetCount() == 0, "initial config map is empty");

	cfg.Set("Server.Host", "127.0.0.1");
	cfg.Set("Server.Port", "8080");
	Report(cfg.Get("Server.Host") == "127.0.0.1", "string property readback matches");
	Report(cfg.Get("Server.Port") == "8080", "string port readback matches");
	Report(cfg.Get("Nonexistent", "fallback") == "fallback", "fallback returned for missing key");

	cfg.SetBool("Server.SSL", true);
	Report(cfg.GetBool("Server.SSL") == true, "bool property true readback");
	cfg.ToggleBool("Server.SSL");
	Report(cfg.GetBool("Server.SSL") == false, "bool property toggles to false");

	cfg.SetNumber("Server.MaxClients", 150);
	Report(cfg.GetNumber("Server.MaxClients") == 150, "integer property readback matches");
	Report(cfg.GetNumber("Temp.Num1", 150, 10, 100) == 100, "integer property clamped to max");
	Report(cfg.GetNumber("Temp.Num2", 50, 100, 500) == 100, "integer property clamped to min");

	cfg.Option("UI.Theme", "DropList");
	Report(cfg.NameExists("UI.Theme"), "option key exists");
	VectorMap<String, String> opts = cfg.GetOptions();
	Report(opts.Find("UI.Theme") >= 0, "option found in GetOptions map");
	VectorMap<String, String> vals = cfg.GetValues();
	Report(vals.Find("Server.Host") >= 0, "value found in GetValues map");
	Report(vals.Find("UI.Theme") < 0, "option omitted from GetValues map");

	String xml = StoreAsXML(cfg, "config");
	Report(!xml.IsEmpty(), "stored XML is non-empty");

	XMLConfig loaded;
	Report(LoadFromXML(loaded, xml), "loaded XML successfully");
	Report(loaded.Name == "TestConfig", "loaded config name matches");
	Report(loaded.Get("Server.Host") == "127.0.0.1", "loaded string property matches");
	Report(loaded.GetBool("Server.SSL") == false, "loaded bool property matches");
	Report(loaded.GetNumber("Server.MaxClients") == 150, "loaded integer property matches");
	Report(loaded.GetOptions().Find("UI.Theme") >= 0, "loaded option property retained");

	cfg.Remove("Server.Host");
	Report(!cfg.NameExists("Server.Host"), "removed property no longer exists");
	cfg.Clear();
	Report(cfg.GetCount() == 0 && cfg.Name.IsEmpty(), "clear resets config completely");
}

static void CheckIniConfig()
{
	printf("\n-- IniConfig: string replacement and character filtering\n");

	String text = "hello world foo bar foo";
	ReplaceString(text, "foo", "baz");
	Report(text == "hello world baz bar baz", "ReplaceString replaces all instances", text);

	String filter_input = "alpha beta gamma";
	String filtered = SetFilter(filter_input, "- ");
	Report(filtered == "alphabetagamma", "SetFilter removes space characters", filtered);

	String filter_input2 = "foo+bar";
	String filtered2 = SetFilter(filter_input2, "-+");
	Report(filtered2 == "foobar", "SetFilter removes plus characters", filtered2);
}

static void CheckFormObject()
{
	printf("\n-- FormObject: geometry, bounds, intersection, selection\n");

	FormObject obj(10, 20, 100, 50);
	Report(obj.GetRect() == Rect(10, 20, 110, 70), "FormObject rect initialized correctly",
	       Format("%d,%d,%d,%d", obj.GetRect().left, obj.GetRect().top, obj.GetRect().right, obj.GetRect().bottom));
	Report(obj.GetSize() == Size(100, 50), "FormObject size matches");
	Report(obj.GetCenterX() == 60, "FormObject center X matches");
	Report(obj.GetCenterY() == 45, "FormObject center Y matches");

	FormObject intersecting(50, 40, 80, 40);
	Report(obj.Intersects(intersecting), "intersecting FormObject detected");

	FormObject non_intersecting(300, 300, 50, 50);
	Report(!obj.Intersects(non_intersecting), "disjoint FormObject reports no intersection");

	Report(!obj.IsSelected(), "FormObject initially not selected");
	obj.SetState(FormObject::SELECTED);
	Report(obj.IsSelected(), "FormObject marked selected successfully");

	obj.Set("Type", "Button");
	obj.Set("Label", "OK");
	obj.Set("Variable", "btn_ok");
	String xml = StoreAsXML(obj, "object");
	Report(!xml.IsEmpty(), "FormObject serialized to XML");

	FormObject deserialized;
	Report(LoadFromXML(deserialized, xml), "FormObject deserialized from XML");
	Report(deserialized.GetRect() == Rect(10, 20, 110, 70), "deserialized rect matches");
	Report(deserialized.Get("Type") == "Button", "deserialized Type matches");
	Report(deserialized.Get("Label") == "OK", "deserialized Label matches");
	Report(deserialized.Get("Variable") == "btn_ok", "deserialized Variable matches");
}

static void CheckFormLayout()
{
	printf("\n-- FormLayout: page size, object collection, XML roundtrip\n");

	FormLayout layout;
	Report(layout.GetFormSize() == Size(400, 300), "default FormLayout size is 400x300");
	Report(layout.GetObjects().IsEmpty(), "initial FormLayout has no objects");

	layout.SetNumber("Form.Width", 640);
	layout.SetNumber("Form.Height", 480);
	Report(layout.GetFormSize() == Size(640, 480), "modified FormLayout size is 640x480");

	layout.GetObjects().Add(FormObject(10, 10, 120, 30));
	layout.GetObjects().Add(FormObject(140, 10, 120, 30));
	Report(layout.GetObjects().GetCount() == 2, "two objects added to layout");

	String xml = StoreAsXML(layout, "layout");
	Report(!xml.IsEmpty(), "FormLayout stored as XML");

	FormLayout loaded;
	Report(LoadFromXML(loaded, xml), "FormLayout loaded from XML");
	Report(loaded.GetFormSize() == Size(640, 480), "loaded FormLayout size matches");
	Report(loaded.GetObjects().GetCount() == 2, "loaded FormLayout object count matches");
	Report(loaded.GetObjects()[0].GetRect() == Rect(10, 10, 130, 40), "first object rect matches");
	Report(loaded.GetObjects()[1].GetRect() == Rect(140, 10, 260, 40), "second object rect matches");

	layout.Clear();
	Report(layout.GetObjects().IsEmpty(), "FormLayout Clear empties objects");
}

static void CheckAnchorResolution()
{
	printf("\n-- ResolveAnchorLayout: coordinate calculations for standard anchors\n");

	Size base_sz(800, 600);
	// Test element: left=10, top=20, width=100, height=50
	struct AnchorCase {
		const char* anchor;
		int expected_left;
		int expected_top;
		dword expected_ha;
		dword expected_va;
	} cases[] = {
		{ "CENTER",        10 - (800 - 100) / 2, 20 - (600 - 50) / 2, FORM_CENTER, FORM_CENTER },
		{ "TOP_CENTER",    10 - (800 - 100) / 2, 20,                  FORM_CENTER, FORM_TOP },
		{ "BOTTOM_CENTER", 10 - (800 - 100) / 2, 600 - 20 - 50,       FORM_CENTER, FORM_BOTTOM },
		{ "CENTER_LEFT",   10,                   20 - (600 - 50) / 2, FORM_LEFT,   FORM_CENTER },
		{ "CENTER_RIGHT",  800 - 10 - 100,       20 - (600 - 50) / 2, FORM_RIGHT,  FORM_CENTER },
		{ "BOTTOM_LEFT",   10,                   600 - 20 - 50,       FORM_LEFT,   FORM_BOTTOM },
		{ "BOTTOM_RIGHT",  800 - 10 - 100,       600 - 20 - 50,       FORM_RIGHT,  FORM_BOTTOM },
		{ "TOP_RIGHT",     800 - 10 - 100,       20,                  FORM_RIGHT,  FORM_TOP },
		{ "TOP_HSIZE",     10,                   20,                  FORM_SIZE,   FORM_TOP },
		{ "CENTER_HSIZE",  10,                   20 - (600 - 50) / 2, FORM_SIZE,   FORM_CENTER },
		{ "BOTTOM_HSIZE",  10,                   600 - 20 - 50,       FORM_SIZE,   FORM_BOTTOM },
		{ "LEFT_VSIZE",    10,                   20,                  FORM_LEFT,   FORM_SIZE },
		{ "CENTER_VSIZE",  10 - (800 - 100) / 2, 20,                  FORM_CENTER, FORM_SIZE },
		{ "RIGHT_VSIZE",   800 - 10 - 100,       20,                  FORM_RIGHT,  FORM_SIZE },
		{ "SIZE",          10,                   20,                  FORM_SIZE,   FORM_SIZE },
		{ "",              10,                   20,                  FORM_LEFT,   FORM_TOP },
	};

	for(const auto& tc : cases) {
		Rect r(Point(10, 20), Size(100, 50));
		dword ha = 999, va = 999;
		ResolveAnchorLayout(r, ha, va, tc.anchor, base_sz);

		bool ok = (r.left == tc.expected_left &&
		           r.top == tc.expected_top &&
		           r.Width() == 100 &&
		           r.Height() == 50 &&
		           ha == tc.expected_ha &&
		           va == tc.expected_va);

		String detail = Format("anchor='%s' -> got left=%d top=%d ha=%d va=%d (expected left=%d top=%d ha=%d va=%d)",
		                       tc.anchor, r.left, r.top, (int)ha, (int)va,
		                       tc.expected_left, tc.expected_top, (int)tc.expected_ha, (int)tc.expected_va);

		Report(ok, Format("Anchor layout resolution for '%s'", tc.anchor), detail);
	}
}

CONSOLE_APP_MAIN
{
	printf("FormCheck: headless gate check for Form/Common data structures and anchor resolution\n");

	CheckXMLConfig();
	CheckIniConfig();
	CheckFormObject();
	CheckFormLayout();
	CheckAnchorResolution();

	printf("\n%s: %d check(s), %d failure(s)\n",
	       failures ? "FAILED" : "PASSED", checks, failures);

	NoMemoryLeaksCheck = true;
	SetExitCode(failures ? 1 : 0);
}
