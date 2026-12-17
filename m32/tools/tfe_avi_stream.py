#!/usr/bin/env python3
"""
m32/tools/tfe_avi_stream.py -- Out-of-process 64-bit GStreamer/libav Indeo5 + MS-ADPCM AVI decoder.

Decodes PC.EXE's MOVIES/*.AVI (IV50 320x240 @ 25fps + MS-ADPCM 22050Hz stereo) and writes
a simple length-prefixed binary packet stream to stdout for src/hal/hal_video.c:
  Header (20 B): struct "<4sIIII" = (b"TFEV", width, height, fps_num, fps_den)
  Packet (9 B + payload): struct "<BII" = (ptype, pts_ms, payload_len)
    ptype == ord('V'): width * height * 4 bytes of BGRx (little-endian 0x??RRGGBB)
    ptype == ord('A'): stereo 44100 Hz S16LE PCM samples
    ptype == ord('E'): end of stream (payload_len == 0)
"""
import os
import signal
import struct
import sys

# Avoid noisy i965 VA-API driver probes in software GStreamer pipelines
os.environ.setdefault("GST_PLUGIN_FEATURE_RANK", "vaapidecodebin:NONE,vaapipostproc:NONE")
os.environ.setdefault("LIBVA_DRIVER_NAME", "dummy")

import gi
gi.require_version("Gst", "1.0")
from gi.repository import Gst


def write_all(out, data: bytes) -> bool:
    try:
        out.write(data)
        return True
    except BrokenPipeError:
        return False


def main() -> int:
    signal.signal(signal.SIGPIPE, signal.SIG_DFL)
    if len(sys.argv) < 2:
        return 2
    avi_path = sys.argv[1]
    if not os.path.isfile(avi_path):
        return 3

    Gst.init(None)

    pipe = Gst.Pipeline.new("tfe-avi")
    src = Gst.ElementFactory.make("filesrc", "src")
    demux = Gst.ElementFactory.make("avidemux", "demux")

    vq = Gst.ElementFactory.make("queue", "vq")
    vdec = Gst.ElementFactory.make("avdec_indeo5", "vdec")
    vconv = Gst.ElementFactory.make("videoconvert", "vconv")
    vcaps = Gst.ElementFactory.make("capsfilter", "vcaps")
    vsink = Gst.ElementFactory.make("appsink", "vsink")

    aq = Gst.ElementFactory.make("queue", "aq")
    adec = Gst.ElementFactory.make("decodebin", "adec")
    aconv = Gst.ElementFactory.make("audioconvert", "aconv")
    aresamp = Gst.ElementFactory.make("audioresample", "aresamp")
    acaps = Gst.ElementFactory.make("capsfilter", "acaps")
    asink = Gst.ElementFactory.make("appsink", "asink")

    if not all([src, demux, vq, vdec, vconv, vcaps, vsink, aq, adec, aconv, aresamp, acaps, asink]):
        return 4

    src.set_property("location", avi_path)
    vcaps.set_property("caps", Gst.Caps.from_string("video/x-raw,format=BGRx"))
    acaps.set_property("caps", Gst.Caps.from_string("audio/x-raw,format=S16LE,channels=2,rate=44100"))

    for sink in (vsink, asink):
        sink.set_property("sync", False)
        sink.set_property("drop", False)
        sink.set_property("max-buffers", 16)
        sink.set_property("emit-signals", False)

    for el in (src, demux, vq, vdec, vconv, vcaps, vsink, aq, adec, aconv, aresamp, acaps, asink):
        pipe.add(el)

    src.link(demux)
    vq.link(vdec)
    vdec.link(vconv)
    vconv.link(vcaps)
    vcaps.link(vsink)

    aq.link(adec)
    aconv.link(aresamp)
    aresamp.link(acaps)
    acaps.link(asink)

    has_audio = [False]

    def on_demux_pad(_elem, pad):
        caps = pad.get_current_caps() or pad.query_caps(None)
        if not caps or caps.get_size() == 0:
            return
        name = caps.get_structure(0).get_name()
        if name.startswith("video/"):
            sp = vq.get_static_pad("sink")
            if sp and not sp.is_linked():
                pad.link(sp)
        elif name.startswith("audio/"):
            sp = aq.get_static_pad("sink")
            if sp and not sp.is_linked():
                pad.link(sp)
                has_audio[0] = True

    def on_adec_pad(_elem, pad):
        caps = pad.get_current_caps() or pad.query_caps(None)
        if not caps or caps.get_size() == 0:
            return
        if caps.get_structure(0).get_name().startswith("audio/"):
            sp = aconv.get_static_pad("sink")
            if sp and not sp.is_linked():
                pad.link(sp)

    demux.connect("pad-added", on_demux_pad)
    adec.connect("pad-added", on_adec_pad)

    out = sys.stdout.buffer
    header_sent = False
    v_frame_idx = 0
    fps_num, fps_den = 25, 1

    pipe.set_state(Gst.State.PLAYING)

    def drain_audio() -> bool:
        if not has_audio[0]:
            return True
        while True:
            asamp = asink.emit("try-pull-sample", 0)
            if asamp is None:
                return True
            abuf = asamp.get_buffer()
            ok, mapinfo = abuf.map(Gst.MapFlags.READ)
            if ok:
                pts_ns = abuf.pts
                pts_ms = 0 if pts_ns == Gst.CLOCK_TIME_NONE else int(pts_ns // 1_000_000)
                pkt = struct.pack("<BII", ord("A"), pts_ms & 0xFFFFFFFF, len(mapinfo.data))
                res = write_all(out, pkt) and write_all(out, mapinfo.data)
                abuf.unmap(mapinfo)
                if not res:
                    return False
        return True

    try:
        while True:
            vsamp = vsink.emit("try-pull-sample", 200 * Gst.MSECOND)
            if vsamp is None:
                if vsink.get_property("eos"):
                    break
                bus = pipe.get_bus()
                msg = bus.pop_filtered(Gst.MessageType.ERROR | Gst.MessageType.EOS)
                if msg is not None:
                    break
                if header_sent and not drain_audio():
                    break
                continue

            if not header_sent:
                st = vsamp.get_caps().get_structure(0)
                w = st.get_value("width")
                h = st.get_value("height")
                ok_fr, fn, fd = st.get_fraction("framerate")
                if ok_fr and fn > 0 and fd > 0:
                    fps_num, fps_den = fn, fd
                if not write_all(out, struct.pack("<4sIIII", b"TFEV", w, h, fps_num, fps_den)):
                    break
                header_sent = True

            if not drain_audio():
                break

            vbuf = vsamp.get_buffer()
            ok, mapinfo = vbuf.map(Gst.MapFlags.READ)
            if ok:
                pts_ns = vbuf.pts
                if pts_ns == Gst.CLOCK_TIME_NONE:
                    pts_ms = int((v_frame_idx * 1000 * fps_den) // fps_num)
                else:
                    pts_ms = int(pts_ns // 1_000_000)
                pkt = struct.pack("<BII", ord("V"), pts_ms & 0xFFFFFFFF, len(mapinfo.data))
                res = write_all(out, pkt) and write_all(out, mapinfo.data)
                vbuf.unmap(mapinfo)
                if not res:
                    break
                v_frame_idx += 1
            out.flush()

        if header_sent:
            drain_audio()
            write_all(out, struct.pack("<BII", ord("E"), 0, 0))
            out.flush()
    finally:
        pipe.set_state(Gst.State.NULL)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
