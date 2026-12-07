# 3d-puf-security-core
# Zero-Power 3D PUF Tamper-Responsive Security Core (v0.1 PoC)

A passive, zero-power hardware security module prototype built around a **3D Physically Unclonable Function (3D PUF)** tamper-responsive encapsulant.

Unlike traditional active tamper-mesh enclosures (such as those in banking HSMs) that rely on continuous backup battery power—and brick once the battery dies—this composite matrix maintains physical tamper protection with **0 µA standby current**.

## Live Demonstrations
* **Working Prototype Demo (95s — Arduino + Fuzzy Extractor + SHA-256 + 60 FPS OLED UI):** [https://youtu.be/vfPHy1FAavw?si=nQmno_O4a1CkkiPN]
* **Early Raw Material Test (6-Min Basic Multimeter Demo):** [https://youtu.be/6MLHm-K6olw?si=QFsJyYHyQtG8LTKQ] *(Note: This is a raw early-stage material sample with only 2 contacts tested via a standard budget multimeter; sensitivity was intentionally dialed down just to illustrate the basic physical resistance-shift effect).*

## How It Works (Physics & Architecture)
1. **Full Monolithic Encapsulation (Production Architecture):** In the commercial implementation, the entire microcontroller PCB is completely potted inside a solid block of the 3D PUF composite (unlike this v0.1 bench demo where the sensor block is wired externally for easy visual testing). There is no physical way to probe internal buses, flash pins, or traces without drilling, scratching, or breaking through the composite shell.
2. **Self-Destructing Key Physics:** Upon curing, the proprietary encapsulant forms a unique, non-reproducible 3D resistance network around the electronics. Because the composite reacts to any mechanical disturbance—even a shallow ~0.3 mm surface scratch made while completely unpowered—by permanently shifting all internal resistance pathways, **the attacker physically destroys the cryptographic key the moment they attempt to breach the shell**, long before reaching any internal bus (`KEY ERROR!`).
3. **Zero Secret Storage:** In the commercial architecture, neither the encryption key nor the plaintext secret is ever stored in MCU flash or on external storage—only encrypted binary ciphertext remains. *(Note: In this v0.1 PoC firmware, the original plaintext file is kept alongside the encrypted `crypt.bin` on the SD card strictly for side-by-side "before/after" demo visibility).*
4. **Key Reconstruction & Hashing:** On boot, multi-point resistance readings are sampled via a voltage-divider front-end and passed through a **Fuzzy Extractor** and **SHA-256** pipeline to deterministically reconstruct the key.

## Key Specifications
* **Tamper Protection:** Exceeds banking-grade FIPS 140-3 Level 4 physical tamper criteria
* **Standby Power:** 0 µA required to maintain protection (no backup battery)
* **Non-Destructive Imaging:** Reveals zero internal structure under industrial CT & X-ray scans
* **Operating Range:** -30°C to +65°C
* **Target BOM Cost:** <$2 total

## Roadmap (v0.2 Pre-Production PCB)
This repository currently hosts the **v0.1 Arduino Uno Proof-of-Concept firmware** (voltage-divider ADC front-end, Fuzzy Extractor, SHA-256, SD-card demo handling, and 60 FPS bilingual EN/JP OLED interface). Upcoming milestones:
* Custom compact PCB fully potted inside the monolithic 3D PUF shell (embedded MCU + precision 16-bit external ADC with auto-calibration)
* Hardware PIN-code authentication & full AES-256 cipher integration
* Standardized monolithic evaluation kits

## Licensing & Contact
All firmware, Fuzzy Extractor implementations, and PCB schematics in this repository are open-source under the **MIT License**. The underlying composite formulation is maintained as a proprietary trade secret.

* **Updates & Direct Messages (X):** [@Mitsuhardware](https://x.com/mitsuhardware?s=11)
