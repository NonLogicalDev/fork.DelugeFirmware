# Phased compressor host check

Run `sh tests/phased_compressor/run.sh <output-directory>` from a configured firmware projection on Apple Silicon macOS.
The check links the production compressor and compares its complete-block output with segmented rendering across block
lengths, wet levels, split sizes and changing active intervals. A golden hash records the original whole-block output.
The host fixture does not establish target timing, concurrent use of the shared dry buffer or hardware behavior.
