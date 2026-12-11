# 6K open gate (offline prototype)

The [standalone C planner](../research/open_gate/bf_open_gate.c) defines a candidate Sigma BF recording mode. It uses [the Sigma FP II recording specification](https://www.sigma-global.com/en/support/download/List%20of%20CINE%20Record%20Settings_ver1.1.pdf) as the behavioral reference. It does not contain FP II code, table bytes, addresses, or sensor settings.

This is not an on-camera BF+ feature. The planner is not linked into the resident payload or available in the menu. Its tests do not read firmware, connect to a camera, or demonstrate BF hardware support.

## Candidate mode

| Setting | Prototype value |
| --- | --- |
| Visible frame | 6016×4012, approximately 3:2 |
| Frame rate | 24000/1001 fps |
| Codec | HEVC Main 10, 4:2:0 |
| Recording | MOV on internal storage, target 200 Mb/s |
| Stabilization and DC crop | Off |

[The BF manual](https://www.sigma-global.com/en/support/download/BF_EN.pdf) lists 6016×4012 stills but 6016×3384 for stock 6K video. Still capture does not establish continuous full-height readout. `bf_og_build_plan` requires explicit BF capabilities for exact native sensor readout, a 1:1 ISP path, encoder geometry, and internal recording at the target rate. On rejection it leaves the caller's existing plan unchanged.

The visible dimensions stay the same at each stage. If the encoder needs more coded rows for alignment, the HEVC conformance window hides only the padding. For example, 6016×4016 coded with a bottom offset of 2 in 4:2:0 units yields 6016×4012 visible. A software x265 encode reproduced those dimensions; that is a geometry check, not a BF encoder test.

## Verify locally

```sh
python3 -B -m unittest discover -s tests -p test_open_gate.py -v
```

The test builds the planner with a host C compiler and uses synthetic capabilities to check frame geometry, rate negotiation, and rejection of cropped or unsupported modes. There are no additional Python dependencies for this test.

## Hardware evidence still needed

1. Determine where stock BF 6K selects the 16:9 crop. Establish continuous, unscaled readout of the full active 6016×4012 window at 24000/1001 fps on the BF itself, not by assuming the FP II's sensor settings apply.
2. Verify that the BF ISP, encoder buffers, and internal MOV recording path accept the full-height frames at that rate.
3. With a supported development build, compare framing-chart recordings at the same lens position. Verify extra scene content above and below the stock frame, not padded or duplicated rows. Check decoded dimensions, timestamps, audio sync, and sustained recording before trying higher rates.
