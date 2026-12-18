// Run from a logged-in macOS session. Exit after the first real redraw.
#include <Application.h>
#include <View.h>
#include <Window.h>
#include <atomic>

static std::atomic<bool> sDrew(false);

class TestView : public BView {
public:
	TestView(BRect bounds)
		: BView(bounds, "test", B_FOLLOW_ALL, B_WILL_DRAW)
	{
	}

	void Draw(BRect) override
	{
		DrawString("Hokku", BPoint(20, 35));
		if (!sDrew.exchange(true))
			be_app->PostMessage(B_QUIT_REQUESTED);
	}
};

#include <MacOSCompatibility.h>
int
main(int argc, char** argv)
{
	status_t status;
	BApplication app("application/x-vnd.Hokku-WindowTest", &status);
	if (status != B_OK)
		return 1;
	BWindow* window = new BWindow(BRect(100, 100, 300, 180), "Hokku test",
		B_TITLED_WINDOW, 0);
	window->AddChild(new TestView(window->Bounds()));
	window->Show();
	app.Run();
	return sDrew ? 0 : 2;
}
