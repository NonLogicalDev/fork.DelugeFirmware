#include <cstring>
extern "C" void fail_service_0() __asm__("__Z10exitUIModej");
extern "C" unsigned char actionLogger[];
int main(int argc, char** argv) {
	if (argc != 2) return 2;
	if (!std::strcmp(argv[1], "function")) fail_service_0();
	if (!std::strcmp(argv[1], "data")) return *static_cast<volatile unsigned char*>(actionLogger);
	return 3;
}
