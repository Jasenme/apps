"""Product-owned observable scenarios for a01-matrix application OTA."""

from __future__ import annotations

import hashlib
import json
import statistics
from pathlib import Path
import re
import threading
import time


CASES = {
    "TC-PROD-A01-OTA-002": {
        "requirement_id": "REQ-PROD-A01-OTA-001",
        "target_version": "0.1.6",
        "invalid": False,
    },
    "TC-PROD-A01-OTA-004": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-009": {
        "requirement_id": "REQ-PROD-A01-OTA-004",
        "target_version": "0.1.7",
        "invalid": False,
        "scenario": "trial-rollback",
    },
    "TC-PROD-A01-OTA-011": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-012": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-013": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-014": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-015": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-016": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-017": {
        "requirement_id": "REQ-PROD-A01-OTA-001",
        "target_version": "0.1.5",
        "invalid": False,
    },
    "TC-PROD-A01-OTA-018": {
        "requirement_id": "REQ-PROD-A01-OTA-004",
        "target_version": None,
        "invalid": True,
        "scenario": "reject-lower-rollback-counter",
    },
    "TC-PROD-A01-OTA-019": {
        "requirement_id": "REQ-PROD-A01-OTA-005",
        "target_version": None,
        "invalid": False,
        "scenario": "reset-during-package-transfer",
    },
    "TC-PROD-A01-OTA-020": {
        "requirement_id": "REQ-PROD-A01-OTA-004",
        "target_version": None,
        "invalid": True,
        "scenario": "reject-lower-rollback-counter",
    },
    "TC-PROD-A01-OTA-021": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-022": {
        "requirement_id": "REQ-PROD-A01-OTA-002",
        "target_version": None,
        "invalid": True,
    },
    "TC-PROD-A01-OTA-023": {
        "requirement_id": "REQ-PROD-A01-OTA-006",
        "target_version": None,
        "invalid": False,
        "requires_package": False,
        "scenario": "cold-start-verification-timing",
    },
}


def describe(case_id: str) -> dict:
    if case_id not in CASES:
        raise KeyError(f"unsupported a01-matrix hardware case: {case_id}")
    return {"case_id": case_id, **CASES[case_id]}


def _version(text: str) -> str | None:
    match = re.search(r"\bproduct=a01-matrix\b[^\n]*?\bversion=([^\s]+)", text)
    return match.group(1) if match else None


def _versions(text: str) -> list[str]:
    return re.findall(r"\bproduct=a01-matrix\b[^\n]*?\bversion=([^\s]+)", text)


def _handoff_count(text: str) -> int:
    return text.count("application image is valid; jumping to application")


def _explicit_loader_rejection(transfer: dict) -> bool:
    rejection = transfer.get("error", "")
    return (
        transfer.get("status") == "failed" and
        (("设备拒绝 OTA 命令 2" in rejection and "result=0" in rejection) or
         re.search(r"设备拒绝数据块 \d+：ack_index=\d+, ack=1", rejection) is not None)
    )


def _verification_timing(text: str) -> dict | None:
    match = re.search(
        r"secure boot verify timing=\d+ cycles=(\d+) hclk_hz=(\d+) "
        r"result=(-?\d+) start=(\d+) end=(\d+)", text)
    if not match:
        return None
    cycles, hclk_hz, result, start, end = map(int, match.groups())
    if cycles <= 0 or hclk_hz <= 0 or result != 0 or end < start:
        return None
    return {"cycles": cycles, "hclk_hz": hclk_hz, "result": result,
            "start": start, "end": end,
            "verification_seconds": cycles / hclk_hz}


def run(context) -> dict:
    """Run UART1 baseline -> UART2 package -> authorized reset -> UART1 outcome."""
    case = describe(context.case_id)
    channels = context.profile["channels"]
    expected_baseline = context.profile.get("baseline_version")
    target_version = context.profile.get("target_version") or case["target_version"]
    package_path = None
    if case.get("requires_package", True):
        package_path = Path(context.local.get("packages", {}).get(context.case_id, "")).expanduser()
        if not package_path.is_file():
            return {"status": "blocked", "passed": False,
                    "reason": f"package is missing for {context.case_id}: {package_path}"}

    if case.get("scenario") == "cold-start-verification-timing":
        sample_count = context.profile["cold_start_samples"]
        measurements = []
        for index in range(sample_count):
            event = context.reset_and_capture(channels["startup_log"], duration=5)
            log = context.serial_text(event)
            version = _version(log)
            timing = _verification_timing(log)
            handoffs = _handoff_count(log)
            if version is None or timing is None or handoffs != 1:
                return {"passed": False, "phase": "cold-start-sample",
                        "sample": index + 1, "version": version,
                        "handoff_count": handoffs,
                        "timing_recorded": timing is not None}
            outcome_path = context.run_dir / event["outcome"]
            outcome = json.loads(outcome_path.read_text(encoding="utf-8"))
            measurements.append({
                "sample": index + 1,
                "version": version,
                **timing,
                "mcu_tracer_command_duration_seconds": outcome.get(
                    "timing", {}).get("duration_seconds"),
            })
        versions = {item["version"] for item in measurements}
        clocks = {item["hclk_hz"] for item in measurements}
        passed = len(versions) == 1 and len(clocks) == 1
        durations = [item["verification_seconds"] for item in measurements]
        return {
            "passed": passed,
            "phase": "cold-start-verification-timing",
            "sample_count": len(measurements),
            "version": measurements[0]["version"],
            "hclk_hz": measurements[0]["hclk_hz"],
            "verification_seconds": {
                "min": min(durations),
                "median": statistics.median(durations),
                "max": max(durations),
            },
            "measurements": measurements,
            "nrst_to_handoff": "requires external timestamp capture; not measured by UART/J-Link host timing",
        }

    baseline_event = context.reset_and_capture(channels["startup_log"], duration=15)
    baseline_log = context.serial_text(baseline_event)
    observed_baseline = _version(baseline_log)
    if observed_baseline is None:
        return {"status": "blocked", "passed": False, "phase": "baseline",
                "expected_version": expected_baseline,
                "observed_version": None,
                "reason": "UART1 did not report an application version"}
    if expected_baseline is not None and observed_baseline != expected_baseline:
        return {"status": "blocked", "passed": False, "phase": "baseline",
                "expected_version": expected_baseline,
                "observed_version": observed_baseline}

    interrupted_transfer = case.get("scenario") == "reset-during-package-transfer"
    if not case["invalid"] and not interrupted_transfer and observed_baseline == target_version:
        return {"status": "blocked", "passed": False, "phase": "baseline",
                "expected_version": f"a version different from {target_version}",
                "observed_version": observed_baseline,
                "reason": "valid package target must differ from the captured baseline"}

    initial_trial_capture = {}
    capture_errors = []
    if case.get("scenario") == "trial-rollback":
        def capture_trial_startup():
            try:
                initial_trial_capture["event"] = context.capture(
                    channels["startup_log"], duration=60)
            except Exception as error:
                capture_errors.append(str(error))

        capture_thread = threading.Thread(target=capture_trial_startup, daemon=True)
        capture_thread.start()
        time.sleep(0.5)

    transfer = context.transfer(
        package_path, channels["upgrade"], allow_invalid=case["invalid"],
        interrupt_after_block=(context.profile.get("interrupt_after_block")
                              if interrupted_transfer else None))
    if interrupted_transfer:
        if transfer.get("status") != "interrupted" or transfer.get("installed"):
            return {"passed": False, "phase": "transfer-interruption",
                    "transfer_status": transfer.get("status"),
                    "transfer_error": transfer.get("error")}
        reset_event = context.reset_and_capture(channels["startup_log"], duration=20)
        startup_log = context.serial_text(reset_event)
        observed_version = _version(startup_log)
        passed = observed_version == observed_baseline
        return {
            "passed": passed,
            "phase": "interrupted-transfer-recovery",
            "baseline_version": observed_baseline,
            "observed_version": observed_version,
            "interrupted_after_block": transfer.get("interrupted_after_block"),
            "block_count": transfer.get("block_count"),
            "package_sha256": hashlib.sha256(package_path.read_bytes()).hexdigest(),
            "transfer_status": transfer.get("status"),
            "package_validation": transfer.get("package_validation"),
        }
    if case.get("scenario") == "reject-lower-rollback-counter":
        package_hash = hashlib.sha256(package_path.read_bytes()).hexdigest()
        if transfer.get("status") == "installed":
            restore_case_id = context.profile["recovery_package_case_id"]
            restore_path = Path(context.local.get("packages", {}).get(
                restore_case_id, "")).expanduser()
            restore_startup = context.reset_and_capture(
                channels["startup_log"], duration=20)
            restore_startup_log = context.serial_text(restore_startup)
            restore_transfer = None
            if restore_path.is_file():
                restore_transfer = context.transfer(restore_path, channels["upgrade"])
            restored_version = None
            if restore_transfer and restore_transfer.get("status") == "installed":
                restored_startup = context.reset_and_capture(
                    channels["startup_log"], duration=20)
                restored_version = _version(context.serial_text(restored_startup))
                stable_startup = context.reset_and_capture(
                    channels["startup_log"], duration=20)
                stable_version = _version(context.serial_text(stable_startup))
            else:
                stable_version = _version(restore_startup_log)
            return {
                "passed": False,
                "phase": "rollback-counter-unexpectedly-accepted",
                "baseline_version": observed_baseline,
                "target_version": target_version,
                "package_sha256": package_hash,
                "transfer_status": transfer.get("status"),
                "recovery_case_id": restore_case_id,
                "recovery_status": restore_transfer.get("status") if restore_transfer else None,
                "recovery_version": restored_version,
                "stable_version": stable_version,
            }
        reset_event = context.reset_and_capture(channels["startup_log"], duration=20)
        observed_version = _version(context.serial_text(reset_event))
        rejected = _explicit_loader_rejection(transfer)
        return {
            "passed": rejected and observed_version == observed_baseline,
            "phase": "rollback-counter-rejection",
            "baseline_version": observed_baseline,
            "observed_version": observed_version,
            "package_sha256": package_hash,
            "loader_rejection_observed": rejected,
            "transfer_status": transfer.get("status"),
            "transfer_error": transfer.get("error"),
        }
    if case.get("scenario") == "trial-rollback":
        capture_thread.join()
    if case["invalid"]:
        explicit_loader_rejection = _explicit_loader_rejection(transfer)
        if not explicit_loader_rejection:
            return {"status": "blocked", "passed": False,
                    "phase": "transfer-rejection", "transfer_status": transfer.get("status"),
                    "transfer_error": rejection}
    elif transfer.get("status") != "installed":
        return {"passed": False, "phase": "transfer", "transfer_status": transfer.get("status"),
                "transfer_error": transfer.get("error")}

    package_hash = hashlib.sha256(package_path.read_bytes()).hexdigest()
    if case.get("scenario") == "trial-rollback":
        allowed_attempts = context.profile["trial_boot_attempts"]
        initial_versions = []
        if "event" in initial_trial_capture:
            initial_versions = _versions(context.serial_text(initial_trial_capture["event"]))
        trial_versions = [v for v in initial_versions if v == target_version]
        rollback_version = None
        for _ in range(allowed_attempts + 1):
            event = context.reset_and_capture(channels["startup_log"], duration=15)
            log = context.serial_text(event)
            version = _version(log)
            if version == target_version:
                trial_versions.append(version)
                continue
            if version == observed_baseline:
                rollback_version = version
                break
            return {"passed": False, "phase": "trial-boot",
                    "trial_versions": trial_versions,
                    "unexpected_version": version,
                    "baseline_version": observed_baseline}
        passed = (not capture_errors and rollback_version == observed_baseline and
                  len(trial_versions) >= allowed_attempts)
        return {
            "passed": passed,
            "phase": "trial-rollback",
            "baseline_version": observed_baseline,
            "target_version": target_version,
            "initial_uart1_versions": initial_versions,
            "observed_trial_versions": trial_versions,
            "rollback_version": rollback_version,
            "initial_capture_errors": capture_errors,
            "package_sha256": package_hash,
            "transfer_status": transfer.get("status"),
            "package_validation": transfer.get("package_validation"),
        }

    if case["invalid"]:
        reset_event = context.reset_and_capture(channels["startup_log"], duration=20)
        startup_log = context.serial_text(reset_event)
        observed_version = _version(startup_log)
        passed = (transfer.get("status") != "installed" and
                  observed_version == observed_baseline)
        confirmation_log = False
        confirmed_version = None
        confirmation_handoffs = None
        confirmation_identities = None
    else:
        candidate_event = context.capture(channels["startup_log"], duration=20)
        startup_log = context.serial_text(candidate_event)
        observed_version = _version(startup_log)
        confirmation_log = "trial image confirmed; reboot not required" in startup_log
        confirmation_handoffs = _handoff_count(startup_log)
        confirmation_identities = len(_versions(startup_log))
        confirmed_event = context.reset_and_capture(
            channels["startup_log"], duration=20)
        confirmed_log = context.serial_text(confirmed_event)
        confirmed_version = _version(confirmed_log)
        passed = (transfer.get("status") == "installed" and
                  observed_version == target_version and
                  observed_version != observed_baseline and
                  confirmation_log and
                  confirmation_handoffs == 1 and
                  confirmation_identities == 1 and
                  confirmed_version == target_version)
    return {
        "passed": passed,
        "phase": "complete",
        "baseline_version": observed_baseline,
        "target_version": target_version,
        "observed_version": observed_version,
        "confirmation_log_observed": confirmation_log,
        "confirmation_window_handoff_count": confirmation_handoffs,
        "confirmation_window_identity_count": confirmation_identities,
        "version_after_confirmation_reset": confirmed_version,
        "package_sha256": package_hash,
        "transfer_status": transfer.get("status"),
        "package_validation": transfer.get("package_validation"),
    }
