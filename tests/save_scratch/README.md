# Save scratch tests

From a projected firmware tree with its generated build dependencies available, run:

```sh
sh tests/save_scratch/run.sh build/save-scratch-test
```

The lease test covers allocation and alignment failures, nested attempts during allocation and release, early returns,
zero-byte requests, and buffer access checks. It models the save roots; it does not run the device UI or write to an SD
card. The serializer test exercises the XML and JSON close methods with the production `FileWriter::closeAfterWriting`
control flow and mocked card operations. It checks logical failure, physical close failure, and reset.
