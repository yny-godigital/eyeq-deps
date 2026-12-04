# Re-record goldens.json

Run this on the Jetson that runs the smoke. Values come from the
official Python examples, never invented.

1. `cd Nrt5.Native.LinuxArm64/smoke/Nrt5Smoke/nrt_sample/python_example`
2. `pip install -r requirements_3.12.txt` (pick the file that matches the
   Jetson Python; 3.10-3.13 exist).
3. Run one example per track against `../example_data`, note the printed
   numbers: classification_stream, detection_stream (obd images),
   segmentation, ocr, anomaly_classification, flowchart.
4. Copy the numbers into `goldens.json` per the schema in Task 4.
5. Re-run the smoke. Expect exit `0` and `result=ok`.
6. Re-record only when hardware or TensorRT changes move values past
   tolerance. Never widen tolerance to fit a red run.
