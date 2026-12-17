#include "storage/storage_manager.h"
#include <cassert>
#include <charconv>
#include <cstdio>
#include <cstdlib>

static bool closeCalled = false, verificationOpenCalled = false;
static Error simulatedCloseError = Error::NONE;

FileWriter::FileWriter() : writeClusterBuffer(static_cast<char*>(std::malloc(65536))), bufferSize(65536) {}
FileWriter::~FileWriter() { std::free(writeClusterBuffer); }
int32_t FileWriter::bytesWritten() { return fileWriteBufferCurrentPos; }
void FileWriter::resetWriter() { fileWriteBufferCurrentPos = 0; fileTotalBytesWritten = 0; fileAccessFailedDuringWrite = false; }
void FileWriter::writeByte(int8_t value) { assert(static_cast<unsigned>(fileWriteBufferCurrentPos) < bufferSize); writeClusterBuffer[fileWriteBufferCurrentPos++] = value; }
void FileWriter::writeChars(char const* text) { while (*text) writeByte(*text++); }
Error FileWriter::writeBufferToFile() { return Error::NONE; }
FRESULT FileWriter::closeWriter() { closeCalled = true; return simulatedCloseError == Error::NONE ? FR_OK : FR_DISK_ERR; }
Error FileWriter::verifyWrittenFile(char const*, char const*) { return Error::NONE; }
extern "C" FRESULT f_open(FIL*, const TCHAR*, BYTE) { verificationOpenCalled = true; return FR_OK; }
void intToString(int32_t value, char* out, int32_t) { auto result = std::to_chars(out, out + 15, value); *result.ptr = 0; }
void intToHex(uint32_t value, char* out, int32_t length) {
	for (int i = length - 1; i >= 0; --i) { out[i] = "0123456789ABCDEF"[value & 15]; value >>= 4; }
	out[length] = 0;
}
#include "real-close.inc"

template<typename Writer>
static void checkWriter() {
	Writer writer;
	writer.reset();
	writer.reportWriteFailure(Error::INSUFFICIENT_RAM);
	writer.reportWriteFailure(Error::FILE_CORRUPTED);
	assert(writer.logicalWriteFailure() == Error::INSUFFICIENT_RAM);
	closeCalled = verificationOpenCalled = false;
	assert(writer.closeFileAfterWriting("path", "start", "end") == Error::INSUFFICIENT_RAM);
	assert(closeCalled && !verificationOpenCalled);
	writer.reset();
	assert(writer.logicalWriteFailure() == Error::NONE);
	closeCalled = verificationOpenCalled = false;
	assert(writer.closeFileAfterWriting("path", "start", "end") == Error::NONE);
	assert(closeCalled && verificationOpenCalled);
	writer.reportWriteFailure(Error::INSUFFICIENT_RAM);
	simulatedCloseError = Error::WRITE_FAIL;
	assert(writer.closeFileAfterWriting() == Error::WRITE_FAIL);
	simulatedCloseError = Error::NONE;
}

int main() {
	checkWriter<XMLSerializer>();
	checkWriter<JsonSerializer>();
	std::puts("XML and JSON write failures close and reset correctly");
}
