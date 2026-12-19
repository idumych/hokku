// ClipboardDropTest: what other Linux applications hand a Hokku app. Opens a
// window; prints each B_SIMPLE_DATA drop's "refs" (files dragged in from a
// file manager, XDND on X11) and, on a key press or after --dump SECONDS,
// what be_clipboard holds (each field's type, size, and refs' paths).
// Run it with a display, e.g. Xvfb + openbox and COSMOE_BACKEND=x11:
//   xclip -selection clipboard -t image/png -i t.png
//   ClipboardDropTest --dump 2   → "clipboard: image/png B_MIME_TYPE <size>"
#include <Application.h>
#include <Clipboard.h>
#include <Entry.h>
#include <MessageRunner.h>
#include <Path.h>
#include <View.h>
#include <Window.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint32 kDump = 'dump';


static void
DumpClipboard()
{
	if (!be_clipboard->Lock()) {
		printf("clipboard: can't lock\n");
		return;
	}
	BMessage* data = be_clipboard->Data();
	int32 fields = data != NULL ? data->CountNames(B_ANY_TYPE) : 0;
	printf("clipboard: %d field(s)\n", (int)fields);
	for (int32 i = 0; i < fields; i++) {
		char* name;
		type_code type;
		int32 count;
		if (data->GetInfo(B_ANY_TYPE, i, &name, &type, &count) != B_OK)
			continue;
		if (type == B_REF_TYPE) {
			entry_ref ref;
			for (int32 j = 0; data->FindRef(name, j, &ref) == B_OK; j++)
				printf("clipboard: %s ref %s\n", name, BPath(&ref).Path());
			continue;
		}
		const void* bytes;
		ssize_t size = 0;
		data->FindData(name, type, &bytes, &size);
		printf("clipboard: %s %s %ld bytes\n", name,
			type == B_MIME_TYPE ? "B_MIME_TYPE" : "other", (long)size);
	}
	be_clipboard->Unlock();
	fflush(stdout);
}


class DropView : public BView {
public:
	DropView(BRect frame)
		:
		BView(frame, "drop", B_FOLLOW_ALL, B_WILL_DRAW)
	{
		SetViewColor(200, 220, 255);
	}

	virtual void AttachedToWindow()
	{
		MakeFocus(true);
	}

	virtual void KeyDown(const char* bytes, int32 numBytes)
	{
		(void)bytes;
		(void)numBytes;
		DumpClipboard();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what != B_SIMPLE_DATA) {
			BView::MessageReceived(message);
			return;
		}
		BPoint where = message->DropPoint();
		ConvertFromScreen(&where);
		entry_ref ref;
		for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
			printf("drop: ref %s at %.0f,%.0f\n", BPath(&ref).Path(), where.x,
				where.y);
		}
		fflush(stdout);
	}
};


class TestWindow : public BWindow {
public:
	TestWindow()
		:
		BWindow(BRect(100, 100, 499, 399), "ClipboardDropTest",
			B_TITLED_WINDOW, B_QUIT_ON_WINDOW_CLOSE)
	{
		AddChild(new DropView(Bounds()));
	}
};


class TestApp : public BApplication {
public:
	TestApp(bigtime_t dumpAfter)
		:
		BApplication("application/x-vnd.hokku-ClipboardDropTest"),
		fDumpAfter(dumpAfter)
	{
	}

	virtual void ReadyToRun()
	{
		(new TestWindow())->Show();
		printf("ready\n");
		fflush(stdout);
		if (fDumpAfter > 0) {
			BMessage dump(kDump);
			BMessageRunner::StartSending(this, &dump, fDumpAfter, 1);
		}
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == kDump) {
			DumpClipboard();
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
		BApplication::MessageReceived(message);
	}

private:
	bigtime_t fDumpAfter;
};


int
main(int argc, char** argv)
{
	bigtime_t dumpAfter = 0;
	if (argc > 2 && strcmp(argv[1], "--dump") == 0)
		dumpAfter = (bigtime_t)(atof(argv[2]) * 1000000);
	TestApp app(dumpAfter);
	app.Run();
	return 0;
}
