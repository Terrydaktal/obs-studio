OBS Studio — Terrydaktal’s recording fork
=========================================

This fork helps you record smaller AV1 videos, keep text sharp at native
resolution and catch missing video before you start recording.
Start with **Settings → Output → Simple → Recording**. Choose a preset,
check the source dimensions under the preview, then use **Fit Canvas to
Source** if the picture is being scaled.

The list below compares this fork with its **OBS Studio 32.2.1** base,
`upstream commit 14e3dae <https://github.com/obsproject/obs-studio/commit/14e3dae77f9893a15d69c8b7bae57ac8ab961f59>`_.
It covers the differences still present, ranked by their impact on recording.
For individual patches, see the `full comparison <https://github.com/Terrydaktal/obs-studio/compare/14e3dae77f9893a15d69c8b7bae57ac8ab961f59...main>`_.

.. contents:: What’s different
   :depth: 1
   :backlinks: none

1. Two AV1 recording presets that configure the whole recording
---------------------------------------------------------------

**Recording Preset** sits above the individual quality and encoder fields.
You can switch from H.264 or HEVC directly, without first finding an AV1
encoder. The two choices have different goals:

* **Small file size (SVT-AV1 CPU preset 5)** is the default for profiles
  without a saved preset. It targets a consistent quality level and lets
  the bitrate vary with the picture. A static desktop can therefore take
  much less space than a moving window at the same resolution and duration.

  * Uses software SVT-AV1, preset **5**, **CRF 45**, ``tune=0``,
    ``lp=6`` and a **16-frame lookahead**. Bounding the lookahead limits
    memory use and the work left after Stop. The older tooltip says CRF 50;
    `the recording code <frontend/utility/SimpleOutput.cpp>`_ sets 45.
  * If SVT-AV1 is unavailable but NVENC AV1 is present, falls back to
    hardware AV1 with resolution-adjusted constant quantisation (CQP,
    starting at 23), rather than the fixed bitrate of the second preset.

* **H.264-size matched (highest quality)** requires NVENC AV1. It spends
  the chosen bitrate on AV1 quality rather than minimising the file size.

  * Uses **constant bitrate** (CBR), with both target and maximum set to
    the Simple Output **Video Bitrate** under Streaming (``VBitrate``).
    For example, 6,000 kb/s budgets about 45 MB of video per minute,
    before audio and container overhead. It does **not** measure a previous
    H.264 file or guarantee a byte-for-byte match to a quality-based encode.
  * Requests Ultra High Quality tuning at creation if the encoder advertises
    it, otherwise High Quality. The settings-update path requests High Quality.

* **Both presets** select Hybrid MP4 and AAC and request a **60-second
  keyframe interval**. Fewer large desktop keyframes save space, at the
  cost of potentially slower seeking and longer gaps between disk writes.
  The presets leave the recording path, audio tracks and streaming encoder
  alone.
* **Both NVENC AV1 paths** request the Main profile, P7, full-resolution
  multipass, adaptive quantisation, two B-frames and lookahead with a
  requested depth of 32. Actual support depends on the GPU and driver.
* **Settings stay in sync.** Selecting a supported preset visibly changes
  and locks Video Encoder, Recording Quality, Recording Format and Audio
  Encoder. The English quality entries now read **High Quality, Small File
  Size** and **Indistinguishable Quality, H.264 Matched Size**. These are
  labels, not measured quality guarantees.
* **Saved per profile.** OBS restores the preset and GPU, writes the
  dependent fields even if they changed programmatically, and reapplies
  them when creating the recording output. A stale HEVC setting can no
  longer silently override a supported AV1 preset. Unsupported combinations
  leave the individual fields editable.
  The Simple Output profile keys are ``RecNVENCProfile`` (``efficiency``
  or ``h264_size``) and ``RecNVENCGPU`` (−1 for Auto).
* **Choose the GPU explicitly.** Recording GPU stays visible beside the
  preset and is disabled for CPU encoding. NVENC properties also offer
  **Auto (use OBS GPU)** or a numbered device, even on single-GPU systems.
  An unknown saved device falls back to Auto in the settings dialog.
* **More encoder controls.** Simple mode lists software SVT-AV1 when
  installed. FFmpeg AV1 properties add CRF alongside CBR, CQP and VBR,
  show the quality field instead of bitrate for CRF, and add SVT preset 5
  to the preset list. The backend accepts SVT tuning and parallelism
  settings (defaults ``tune=1``, ``lp=0`` outside the preset). Logs identify
  the enforced preset, encoder options and handling of delayed frames.

2. Fit the canvas to a cropped window without shrinking the text
----------------------------------------------------------------

* **See all three sizes beside Scale to Window.** Source shows the visible
  pixels after the scene-item crop, plus the native dimensions when cropped.
  Canvas is the scene’s working area. Output is the live OBS video output
  size, falling back to the configured size until video is ready.
* **Spot scaling before recording.** The readout updates on selection and
  every 250 ms. It distinguishes initialisation, no selection, multiple
  selections and unavailable dimensions. A mismatch in size or transform
  shows **not matched**, or **mismatch — stop output to fit**. A match
  needs no extra label. The text is selectable and shrinks to keep the
  button visible; hover for the full readout.
* **Fit Canvas to Source** is available beside the readout and replaces
  **Resize output (source size)** in the source context menu. It resizes
  the canvas to the cropped source, rather than scaling the source to fill
  an existing canvas. Merely selecting or resizing a window never triggers
  a fit.
* **No source selection required.** A single eligible selection wins.
  Otherwise OBS uses the scene’s only eligible item or offers a menu of
  source names and cropped dimensions. It searches inside groups, skips
  group containers and audio-only items, and requires at least 32 × 32
  visible pixels.
* **Preserve the crop and restore 1:1 placement.** The chosen item moves
  to the top left at (0, 0), with unit scale, zero rotation and no bounding
  box or crop-to-bounds. The profile dimensions and scene are saved.
  Other sources are not fitted; every scene sharing the canvas is affected.
* **Account for output alignment.** The canvas keeps the exact dimensions.
  OBS still rounds output width down to a multiple of four and height down
  to an even number. A 1106 × 650 source can therefore match a 1106 × 650
  canvas and a 1104 × 650 output. The readout recognises that difference.
* **Confirm before changing the layout.** OBS names the target and size,
  explains the effect on other scenes, then rechecks the target and size
  after the prompt. Changing selection cannot redirect the fit. Removing or
  resizing the target, changing scenes, closing OBS or starting output
  cancels an unsafe fit.
* **Protect active output.** Both actions are unavailable while recording,
  streaming, running the replay buffer or using the virtual camera.
  Tooltips explain why. OBS prevents overlapping fits, avoids unnecessary
  video resets and restores the old dimensions if a reset fails.

3. Detect failed PipeWire captures and retry before recording
-------------------------------------------------------------

* **Check the selected source under the preview.** Linux PipeWire screen,
  window and legacy desktop captures report **Not selected**, **Waiting
  for frame**, **Live** or **Failed**. The toolbar updates twice a second
  while visible and hides the controls for unsupported sources.
* **Live means OBS imported a picture.** Accepting the desktop picker,
  negotiating dimensions or connecting a stream is no longer enough.
  If a visible source receives no usable first frame within five seconds,
  the status changes to Failed. A late first frame can still recover it.
  Static desktops do not time out after the first frame.
* **Tell cancellation from failure.** Cancelling the picker returns to
  Not selected. OBS detects failed portal requests, missing or malformed
  stream results, closed sessions, connection loss, stream errors and
  incompatible formats. Logs record the first imported frame and failures.
* **Retry Capture** reopens just that source. It uses the saved single-use
  permission when available and accepts a replacement from the desktop.
  The picker may reopen if permission cannot be restored. Reselecting
  through Properties deliberately discards the old permission. Retry is
  disabled until a capture has been selected.
* **Check the recording, not just the preview.** Starting manually with
  the button or hotkey warns if a visible PipeWire source in the actual
  Program output is waiting or failed. OBS follows active transitions,
  nested scenes and groups, skips hidden items and lists each affected
  source once, even in Studio Mode.
* **Cancel** is the safe default; **Record Anyway** is available. The
  hotkey releases its lock before the prompt opens, repeated requests
  cannot stack prompts, and automated starts are unchanged.
* **Safer reconnects.** OBS cancels old requests, ignores callbacks for
  expired sources, unsubscribes from closed sessions and waits for
  rendering to release the old stream. Failed connections now clean up
  thread loops, listeners, textures and file descriptors. The camera
  portal also checks for a failed connection.

These checks detect missing frames and reported errors. They do not
inspect pixel colours, detect every freeze after startup or repair a
crash in the desktop’s own window picker. Retry does not restart PipeWire
or the compositor.

4. Keep recording when the CPU gets busy
----------------------------------------

* **Temporary encoder lag no longer ends a small-file CPU recording.**
  The Simple Output SVT-AV1 path accepts valid packets more than five
  seconds late. Previously the shared FFmpeg timeout could stop the
  recording and lose the queued ending.
* **Keep the chosen quality.** OBS logs one warning per delay episode
  and logs recovery once the pause-adjusted delay falls to 2.5 seconds
  or less. A normal Stop can finish processing frames up to the requested
  endpoint, so finalisation can take longer. No unbounded queue or automatic
  quality downgrade is added. Real encoding errors still fail; streaming
  and other encoders retain their existing timeout by default.
* **More CPU time for recordings on Linux.** With a working systemd user
  manager, OBS requests a dedicated temporary scope for its own process
  and threads. It raises ``CPUWeight`` from **100 to 1000** while recording,
  including the time spent finishing queued frames. This applies across
  recording encoders and does not boost the launching terminal or unrelated
  jobs. It is a relative scheduling preference, not reserved cores or a
  promise of real-time performance.
* **Restore normal scheduling** after recording finishes, a start fails
  or OBS shuts down. Requests run asynchronously over the user D-Bus,
  handle rapid starts and stops, and recover from uncertain scope creation.
  Calls time out after 1.5 seconds with two seconds between retries and
  a limit of three failures. OBS logs the result and keeps recording if
  the service or permissions are unavailable. No root access is needed;
  other platforms keep their normal scheduling.

5. Choose higher frame rates and follow a recording from start to finish
------------------------------------------------------------------------

* **Eight additional common frame rates.** Settings → Video → Common FPS
  Values adds **75, 90, 100, 120, 144, 165, 180 and 240 FPS** above the
  previous ceiling of 60. The saved profile values are read back as the
  requested frame rates instead of falling through to 30 FPS.
* **See the recording encoder beside FPS.** The new ``REC:`` field prefers
  the active encoder and shows the current SVT preset, for example
  ``REC: SVT-AV1 CPU P5``. It also recognises NVENC AV1, H.264 and HEVC,
  x264 CPU, custom FFmpeg and other encoders by display name or ID.
  While idle it reads the Simple or Advanced profile, including setups
  that reuse the streaming encoder.
* **See the current file size beside the timer.** A readout such as
  ``00:00:11 · ≈9.1 KiB`` updates once per second for local recordings,
  including custom FFmpeg file output. It skips network URLs, follows
  the current file rather than the whole session, resets on each split
  and disappears when recording stops.
* **Understand buffered recordings.** Hybrid MP4 and MOV can hold encoded
  data in memory while the file on disk is still empty. OBS shows
  **Buffering…** before a size is available, then prefixes the encoded
  media estimate with **≈** when it exceeds the on-disk size. An unmarked
  number is the measured file size. Final container overhead can change it.
* **No forced writes or waiting on the writer.** One background file
  query runs at a time. OBS discards stale results, checks the active
  path before reading the muxer’s byte counter and skips that reading
  if the writer is busy. Split notifications distinguish the finished
  file from the new one before the counter is displayed.
* **Show Recording in Folder** appears in Controls after a successful
  local save. Its tooltip shows the path. It tracks the latest completed
  segment and switches to the converted file after a successful automatic
  remux. It is disabled during recording.
* **Highlight the exact video in PCManFM.** On Linux, OBS checks the
  default directory handler asynchronously, with a two-second timeout.
  When it is ``pcmanfm.desktop``, OBS passes the encoded filename to the
  PCManFM fork’s ``?select=`` handler. Other managers or a failed launch
  fall back to opening the containing folder. Missing files and folder
  launch failures are reported in the status bar.
* **A stable window title.** The title stays **OBS** across profile,
  scene collection, Studio Mode, safe mode and portable mode changes.
  The full version remains available in About and ``obs --version``.

6. Start faster and pick the right hardware encoder on Linux
------------------------------------------------------------

* **Skip irrelevant Quick Sync probes.** A shared libdrm helper reads
  PCI vendor information before starting an encoder. Quick Sync clears
  each adapter result, skips known non-Intel devices and still probes
  Intel or unidentified hardware, including non-PCI devices.
* **Use the right VA-API driver per device.** If the session forces
  ``LIBVA_DRIVER_NAME=nvidia``, AMD devices use ``radeonsi`` and Intel
  devices use ``iHD``. The correction applies during discovery and FFmpeg
  hardware-device creation for recording. It preserves NVIDIA devices,
  unknown hardware, other driver choices and the process environment.
  Logs show the inherited setting and skipped probes.
* **Probe once per device, not once per codec.** A single successful
  VA-API initialisation checks H.264, HEVC and AV1. OBS reuses positive
  and negative results, including devices that can decode but not encode.
  Device lists filter by the requested codec rather than assuming H.264.
* **Find devices even when render-node numbers have gaps.** OBS scans
  actual nodes, resolves aliases to the same GPU, detects replacement
  devices and refreshes capabilities when encoder properties open.
  A failed initialisation can be retried after one second instead of
  hiding the device for the rest of the session.
* **Safe concurrent checks.** The cache serialises lookups, keeps returned
  device paths valid across refreshes, and frees them on module unload.
  Failed display and driver setup now releases associated resources.
* **Measured effect:** on the mixed-GPU system used for development,
  these changes together reduced OBS’s internal initialisation time from
  **2.755 s to 0.684 s** (about 75%). That `measurement <https://github.com/Terrydaktal/obs-studio/commit/4db250aa812b215e81d0d139bc4c74005ae57660>`_
  excludes desktop launch overhead and is not a cold-start guarantee.

7. Identify each build and reproduce the fork’s checks
------------------------------------------------------

* **Trace reports to a specific build.** The public label follows
  ``UPSTREAM-forkREBASES.REWRITES.COMMITS-BUILD``. For example,
  ``32.2.1-fork0.0.15-0`` is the first build of the fifteenth fork commit.
  The numeric OBS compatibility version stays separate. The full commit
  ID and a flag for uncommitted changes are recorded separately from the label.
* **Keep independent counters.** Git counts first-parent commits after
  `FORK-BASE <FORK-BASE>`_. New commit hashes start a new build sequence,
  including amendments. Dirty rebuilds continue the same sequence. Parallel
  builds share a locked counter, migrate older records and write metadata
  atomically. Only deliberate upstream moves and full history rewrites
  change the two manual counters in ``FORK-VERSION`` and ``FORK-HISTORY.json``.
* **Build from a checkout or a verified source export.** Keep the history
  back to the recorded base, or supply matching source metadata when
  building without Git. Missing or inconsistent export identities are
  rejected. Generated build numbers, manifests, checksums and Python
  caches are ignored by Git; the source templates and history stay tracked.

Where the changes live
~~~~~~~~~~~~~~~~~~~~~~

::

    frontend/                Recording UI, presets, fitting, status and CPU scheduling
      tests/                 Linux scheduling tests
    plugins/
      linux-pipewire/        Portal sessions, frame health and capture tests
      obs-ffmpeg/            AV1, delay handling, VA-API and encoder tests
      obs-nvenc/             GPU selection and English device labels
      obs-outputs/           Buffered MP4/MOV size reporting
      obs-qsv11/             Intel adapter filtering
    shared/obs-drm-helpers/  Common GPU identification and driver rules
    cmake/ and libobs/       Build identity and public version reporting
    scripts/                 Versioning and source exports
    tests/                   Version, history and Qt title checks

Build and release tools
~~~~~~~~~~~~~~~~~~~~~~~

The normal CMake build runs the version steps automatically. It needs Bash
and Python 3 in addition to the upstream build dependencies. Linux Quick
Sync now links libdrm. See `Fork versioning <FORK-VERSIONING.md>`_ for the
counter files, overrides and release procedures.

* **Read the source identity:** ``scripts/source-version.sh`` prints the
  version with a short hash and dirty marker when applicable; ``--commit``
  prints the full hash. ``python3 scripts/fork_version.py source``
  returns JSON. These queries do not consume build numbers.
* **Generate the binary’s version:** CMake calls
  ``scripts/generate-build-header.sh HEADER [TEMPLATE]``. It calls
  ``scripts/build-version.sh [OUTPUT_DIR]``, which uses the Python helper’s
  ``reserve`` operation to allocate a build, write text and JSON metadata
  and print the build label. The header generator substitutes the label
  and commit into ``fork-version.h.in`` for libobs. The helper also supports
  exporting build variables for Cargo consumers.
* **Export without Git:** ``scripts/source-snapshot.sh DESTINATION`` copies
  working files, including non-ignored untracked files, or uses a supplied
  source manifest. It writes the file list, SHA-256 checksums and source
  identity, and checks that the revision did not change during export.
* **Record exceptional history changes:** ``scripts/bump-version.sh history``
  records a completed full rewrite; ``rebase --base COMMIT --upstream VERSION``
  records a completed upstream move. Both delegate to ``fork_version.py``.
  Neither performs a rebase, commits files or pushes anything.

Regression tests
~~~~~~~~~~~~~~~~

* Configure with ``-DENABLE_UNIT_TESTS=ON`` (off by default), build the
  test targets and run ``ctest --test-dir BUILD_DIR --output-on-failure``.
  Available tests depend on the platform and enabled plugins:

  * ``ffmpeg-video-encoder-delay`` — delayed and missing packets, pause
    offsets, warning suppression, recovery, timeouts and real codec errors.
  * ``recording-cpu-priority`` — scope isolation, rapid start/stop, retries,
    failed starts and cleanup on a private D-Bus. The executable’s optional
    ``--systemd`` mode checks actual scheduling weights.
  * ``pipewire-capture-health`` — first-frame timing, visibility, static
    captures, late recovery and failure states.
  * ``vaapi-device-cache`` — vendor and driver selection, device aliases,
    gaps, replacements, transient errors, concurrent lookups and cleanup.

* Run ``tests/test-fork-version.py`` and ``tests/test-history-versioning.py``
  with Python 3 to check incremental builds, parallel counters, migration,
  history rules and Git-free exports. ``tests/test-window-title.py`` compiles
  an offscreen Qt probe to verify repeated title refreshes without opening
  OBS or touching a user profile.

Upstream OBS Studio
-------------------

.. image:: https://github.com/obsproject/obs-studio/actions/workflows/push.yaml/badge.svg?branch=master
   :alt: OBS Studio Build Status - GitHub Actions
   :target: https://github.com/obsproject/obs-studio/actions/workflows/push.yaml?query=branch%3Amaster

.. image:: https://badges.crowdin.net/obs-studio/localized.svg
   :alt: OBS Studio Translation Project Progress
   :target: https://crowdin.com/project/obs-studio

.. image:: https://img.shields.io/discord/348973006581923840.svg?label=&logo=discord&logoColor=ffffff&color=7389D8&labelColor=6A7EC2
   :alt: OBS Studio Discord Server
   :target: https://obsproject.com/discord

What is OBS Studio?
~~~~~~~~~~~~~~~~~~~

OBS Studio is software designed for capturing, compositing, encoding,
recording, and streaming video content, efficiently.

It's distributed under the GNU General Public License v2 (or any later
version) - see the accompanying COPYING file for more details.

Quick Links
~~~~~~~~~~~

- Website: https://obsproject.com

- Help/Documentation/Guides: https://github.com/obsproject/obs-studio/wiki

- Forums: https://obsproject.com/forum/

- Build Instructions: https://github.com/obsproject/obs-studio/wiki/Install-Instructions

- Developer/API Documentation: https://obsproject.com/docs

- Donating/backing/sponsoring: https://obsproject.com/contribute

- Bug Tracker: https://github.com/obsproject/obs-studio/issues

Contributing
~~~~~~~~~~~~

- If you would like to help fund or sponsor the project, you can do so
  via `Patreon <https://www.patreon.com/obsproject>`_, `OpenCollective
  <https://opencollective.com/obsproject>`_, or `PayPal
  <https://www.paypal.me/obsproject>`_.  See our `contribute page
  <https://obsproject.com/contribute>`_ for more information.

- If you wish to contribute code to the project, please make sure to
  read the coding and commit guidelines:
  https://github.com/obsproject/obs-studio/blob/master/CONTRIBUTING.md
  
- Code for the project follows the code style guidelines, located
  here: https://github.com/obsproject/obs-studio/blob/master/CODESTYLE.md

- Developer/API documentation can be found here:
  https://obsproject.com/docs

- If you wish to contribute translations, do not submit pull requests.
  Instead, please use Crowdin.  For more information read this page:
  https://obsproject.com/wiki/How-To-Contribute-Translations-For-OBS

- Contributors to OBS Studio and related repositories are expected to
  follow our Code of Conduct, which can be read here:
  https://github.com/obsproject/obs-studio/blob/master/COC.rst

- Other ways to contribute are by helping people out with support on
  our forums or in our community chat.  Please limit support to topics
  you fully understand -- bad advice is worse than no advice.  When it
  comes to something that you don't fully know or understand, please
  defer to the official help or official channels.


SAST Tools
~~~~~~~~~~

`PVS-Studio <https://pvs-studio.com/pvs-studio/?utm_source=website&utm_medium=github&utm_campaign=open_source>`_ - static analyzer for C, C++, C#, and Java code.
