#!/usr/bin/env python3
"""Synthetic streams executed by the actual stock Thumb-2 decoder."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path

from stock_decoder_emu import POSITION, StockMachine, u8, u16

OUT = Path(__file__).with_name("decoder_results.json")
GAP_TRACE = {
    0x0801CB00, 0x0801CB04, 0x0801CDB2, 0x0801CDBC, 0x0801CDC2,
    0x0801CDC6, 0x0801CDCE, 0x0801CDD2, 0x0801CE94,
}
CALLBACKS = {
    0x08023724: "schedule_or_angle_callback",
    0x08024F9C: "scheduler_query_1",
    0x08022BD4: "scheduler_query_2",
    0x0802351C: "scheduler_query_3",
    0x08022E30: "scheduler_update",
    0x0802F858: "output_callback",
}
WRITE_WATCH = {
    POSITION, 0x200019D1, 0x20001986, 0x2000198A, 0x20001985,
    0x2000198D, 0x2000198F, 0x20001990, 0x20001991, 0x20001992,
    0x200019CE, 0x200019A4, 0x200019A6, 0x2000199A, 0x2000199F,
    0x2000199D, 0x200019B0, 0x200019AB,
}


class Stream:
    def __init__(self, period=1000, start=0):
        self.machine = StockMachine()
        self.init = self.machine.prepare_decoder()
        self.machine.trace_addresses = GAP_TRACE | set(CALLBACKS)
        self.machine.write_watch = WRITE_WATCH
        self.period = period
        self.now = start
        self.events = []

    def emit(self, source=0, dt=None, period=None, label=""):
        if dt is None:
            dt = self.period
        if period is None:
            period = dt
        self.now = (self.now + dt) & 0xFFFF
        before = {
            "position": u8(self.machine.uc, POSITION),
            "state": u8(self.machine.uc, 0x200019D1),
            "free_index": u8(self.machine.uc, 0x20001986),
            "sync_marker": u8(self.machine.uc, 0x200019A1),
            "status": u8(self.machine.uc, 0x200019CE),
        }
        event = self.machine.decoder_event(self.now, source, period)
        event["index"] = len(self.events)
        event["dt"] = dt
        event["label"] = label
        event["before"] = before
        for item in event["trace"]:
            if item["pc"] in CALLBACKS:
                item["callback"] = CALLBACKS[item["pc"]]
        self.events.append(event)
        return event


def virtual_cycle(stream: Stream, label="virtual"):
    for slot in range(60):
        stream.emit(source=slot >= 58, label=f"{label}:slot{slot}")


def virtual_then_physical(stream: Stream, long_interval=None, cycles=2):
    if long_interval is None:
        long_interval = 3 * stream.period
    virtual_cycle(stream, "startup")
    stream.emit(source=0, label="startup:first_real_after_two_source1")
    for cycle in range(1, cycles):
        for slot in range(1, 60):
            dt = long_interval if slot == 58 else stream.period
            stream.emit(source=0, dt=dt, label=f"physical{cycle}:slot{slot}")
    for slot in range(3):
        stream.emit(source=0, label=f"post_gap:slot{slot}")


def compact_event(event):
    keys = (
        "index", "label", "dt", "source", "timestamp", "state", "position",
        "free_index", "sync_flag", "status", "gap_accept_count",
        "noise_saturated_count", "unexpected_count", "late_gap_count",
        "noise_count", "decoder_error_count", "current_interval", "before",
    )
    result = {key: event[key] for key in keys}
    result["gap_trace"] = [x for x in event["trace"] if x["pc"] in GAP_TRACE]
    result["callbacks"] = [x for x in event["trace"] if x["pc"] in CALLBACKS]
    result["writes"] = event["writes"]
    return result


def interesting(events, include_callbacks=False):
    result = []
    for event in events:
        labels = ("startup:first", "physical", "anomaly", "recovery")
        if any(x in event["label"] for x in labels) or event["trace"] and not include_callbacks:
            if include_callbacks or event["gap_trace"] or "startup:first" in event["label"]:
                result.append(compact_event(event))
    return result


def baseline(period, start=0):
    stream = Stream(period, start)
    for cycle in range(5):
        virtual_cycle(stream, f"cycle{cycle}")
    normalized = [(e["source"], e["state"], e["position"], e["free_index"]) for e in stream.events]
    sync = [compact_event(e) for e in stream.events if e["label"].endswith("slot0") and e["index"] > 0]
    return {
        "period": period,
        "start": start,
        "init": stream.init,
        "sequence_sha256": hashlib.sha256(json.dumps(normalized).encode()).hexdigest(),
        "normalized_final_20": normalized[-20:],
        "cycle_start_events": sync,
        "callback_at_first_sync": [x for x in stream.events[60]["trace"] if x["pc"] in CALLBACKS],
    }


def physical_gap(long_interval, period=1000):
    stream = Stream(period)
    virtual_then_physical(stream, long_interval, cycles=2)
    return {
        "period": period,
        "long_interval": long_interval,
        "events": [compact_event(e) for e in stream.events if any(t["pc"] in GAP_TRACE for t in e["trace"]) or e["index"] in (60, 118, 119, 120, 121, 122)],
    }


def anomaly(kind, period=1000):
    stream = Stream(period)
    virtual_cycle(stream, "startup")
    stream.emit(label="startup:first_real_after_two_source1")
    for slot in range(1, 60):
        if kind == "missing" and slot == 20:
            continue
        if kind == "extra" and slot == 20:
            stream.emit(dt=period // 2, label="anomaly:extra_half_before_slot20")
            stream.emit(dt=period - period // 2, label="anomaly:original_slot20_after_extra")
            continue
        if kind == "double" and slot == 20:
            stream.emit(dt=0, label="anomaly:double_zero_delta_before_slot20")
        if kind == "noise_loss" and 20 <= slot <= 24:
            stream.emit(source=1, label=f"anomaly:five_source1_slot{slot}")
            continue
        if kind == "silent_loss" and 20 <= slot <= 24:
            continue
        dt = period
        source = 0
        label = f"anomaly_cycle:slot{slot}"
        if slot == 58:
            dt = 3 * period
            label = "recovery:physical_gap_slot58"
        stream.emit(source=source, dt=dt, label=label)
    virtual_cycle(stream, "recovery")
    stream.emit(label="recovery:first_real_after_two_source1")
    selected = [e for e in stream.events if e["index"] >= 78 or any(t["pc"] in GAP_TRACE for t in e["trace"])]
    return {"kind": kind, "period": period, "events": [compact_event(e) for e in selected]}


def predicate_tests():
    machine = StockMachine()
    machine.prepare_decoder()
    pairs = [
        (127, 512), (128, 512), (51, 128), (207, 512), (208, 512),
        (287, 128), (288, 128), (307, 128), (308, 128),
        (544, 128), (563, 128), (564, 128), (1000, 0),
        (65535, 1), (65535, 2), (65535, 4),
    ]
    results = [machine.gap_predicate(p, c) for p, c in pairs]
    quotient_sweep = []
    for k in range(8):
        for q in (31 + 256 * k, 32 + 256 * k, 51 + 256 * k, 52 + 256 * k):
            quotient_sweep.append(machine.gap_predicate(q, 128))
    return {"pairs": results, "quotient_band_edges_k0_to_k7": quotient_sweep}


def cam_probe():
    results = []
    for cam_count, half, match in (
        (0, 0, 0), (0, 1, 0), (1, 0, 0), (1, 1, 0),
        (1, 0, 1), (2, 0, 0), (2, 0, 1),
    ):
        stream = Stream()
        virtual_cycle(stream, "startup")
        stream.machine.uc.mem_write(0x2000199D, bytes([cam_count]))
        stream.machine.uc.mem_write(0x200019B0, bytes([half]))
        stream.machine.uc.mem_write(0x200019B1, bytes([match]))
        event = stream.emit(label="startup:first_real_after_two_source1")
        results.append({
            "cam_count_199d": cam_count,
            "half_before_19b0": half,
            "match_before_19b1": match,
            "event": compact_event(event),
            "cam_half_19b0": u8(stream.machine.uc, 0x200019B0),
            "phase_position_19ab": u8(stream.machine.uc, 0x200019AB),
        })
    return results


def startup_trace():
    stream = Stream()
    for index in range(13):
        stream.emit(label=f"startup_trace:{index}")
    return [compact_event(e) for e in stream.events]


def external_reinit():
    stream = Stream()
    virtual_cycle(stream, "startup")
    stream.emit(label="startup:first_real_after_two_source1")
    for slot in range(1, 4):
        stream.emit(source=1, label=f"anomaly:noise_slot{slot}")
    frozen = compact_event(stream.events[-1])
    stream.machine.uc.mem_write(0x20001953, b"\x01")
    reinit_return = stream.machine.call(0x08019974)
    after_reinit = stream.machine.snapshot([
        ("state", 0x200019D1, 1), ("position", POSITION, 1),
        ("mode", 0x20001951, 1), ("high", 0x20001998, 2),
        ("low", 0x20001994, 2),
    ])
    virtual_cycle(stream, "recovery")
    recovered = stream.emit(label="recovery:first_real_after_two_source1")
    return {
        "frozen": frozen,
        "reinit_return": reinit_return,
        "after_reinit": after_reinit,
        "recovered": compact_event(recovered),
    }


def main():
    output = {
        "evidence": "Unicorn 2.1.4 execution of stock Thumb-2; no decoder reimplementation",
        "predicate": predicate_tests(),
        "startup_trace": startup_trace(),
        "baselines": [baseline(p) for p in (250, 1000, 4096, 19994, 19995, 20000)] + [baseline(1000, 60000)],
        "physical_gaps": [physical_gap(d) for d in (2461, 2462, 4000, 4001, 415, 416, 444, 445)],
        "anomalies": [anomaly(k) for k in ("extra", "missing", "double", "noise_loss", "silent_loss")],
        "cam_probe": cam_probe(),
        "external_reinit": external_reinit(),
    }
    OUT.write_text(json.dumps(output, indent=2) + "\n")
    print(OUT)
    for baseline_result in output["baselines"]:
        print("baseline", baseline_result["period"], baseline_result["start"], baseline_result["sequence_sha256"])
    for gap in output["physical_gaps"]:
        traces = [t for e in gap["events"] for t in e["gap_trace"] if t["pc"] in (0x0801CDC6, 0x0801CDD2, 0x0801CB04)]
        print("physical_gap", gap["long_interval"], [(e["index"], e["position"], e["state"]) for e in gap["events"]], traces)
    for anomaly_result in output["anomalies"]:
        events = anomaly_result["events"]
        print("anomaly", anomaly_result["kind"], "events", len(events), "final", [(e["label"], e["state"], e["position"], e["status"], e["decoder_error_count"]) for e in events[-3:]])


if __name__ == "__main__":
    main()
