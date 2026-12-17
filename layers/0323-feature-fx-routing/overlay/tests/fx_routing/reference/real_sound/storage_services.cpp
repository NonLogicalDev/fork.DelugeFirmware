#include "storage/storage_manager.h"
#include <cassert>
#include <cstdlib>

FileWriter::FileWriter() : writeClusterBuffer(static_cast<char*>(std::malloc(65536))), bufferSize(65536) {}
FileWriter::~FileWriter() { std::free(writeClusterBuffer); }
int32_t FileWriter::bytesWritten() { return fileWriteBufferCurrentPos; }
void FileWriter::resetWriter() { fileWriteBufferCurrentPos = 0; fileTotalBytesWritten = 0; }
void FileWriter::writeByte(int8_t value) {
	assert(static_cast<unsigned>(fileWriteBufferCurrentPos) < bufferSize);
	writeClusterBuffer[fileWriteBufferCurrentPos++] = value;
}
void FileWriter::writeChars(char const* text) { while (*text) writeByte(*text++); }
Error FileWriter::closeAfterWriting(char const*, char const*, char const*) { return Error::NONE; }
