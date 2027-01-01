#include <amb/bus.h>

namespace {

bool gPongReceived = false;

void onPing(const amb::type::Message& request)
{
	amb::Bus::reply(request);
}

void onPong(const amb::type::Message&)
{
	gPongReceived = true;
}

} // namespace

int main()
{
	auto& bus = amb::Bus::getInstance();
	bus.bindEvent("ping", onPing);

	// 发送 ping，不携带数据。onPing 回信时，Bus 会立即调用 onPong。
	bus.emit({ "ping", nullptr, onPong });

	bus.unbindEvent("ping", onPing);
	return gPongReceived ? 0 : 1;
}
