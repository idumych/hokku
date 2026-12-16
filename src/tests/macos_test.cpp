// Exercise the public kits and load the native backend without a GUI session.
#include <locale.h>
#include <string.h>
#include <Locale.h>
#include <Message.h>
#include <String.h>
#include <CosmoeBackend.h>
#include <vector>

int
main()
{
	BString text("Hokku");
	text << " on macOS";
	BMessage message('test');
	if (message.AddString("name", text.String()) != B_OK)
		return 1;
	std::vector<char> buffer(message.FlattenedSize());
	BMessage copy;
	const char* name = NULL;
	if (message.Flatten(buffer.data(), buffer.size()) != B_OK
		|| copy.Unflatten(buffer.data()) != B_OK
		|| copy.FindString("name", &name) != B_OK
		|| strcmp(name, "Hokku on macOS") != 0)
		return 2;

	using namespace BPrivate;
	CosmoeBackendFactory* factory = CosmoeBackendFactory::Instance();
	CosmoeBackend* backend = factory->GetBackend(BACKEND_COCOA);
	if (backend == NULL || backend->GetType() != BACKEND_COCOA)
		return 3;
	factory->ReleaseBackend();
	return 0;
}
