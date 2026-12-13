# Measured boot with an I2C Cr50 and EDK II

This option is for AMD boards where coreboot already drives a Google
Cr50 through a DesignWare I2C controller. It connects the SHA-256
measurements in CBMEM to the standard EFI TCG2 protocol. It leaves
the existing TPM defaults in place on other configurations.

## Platform requirements

Coreboot must initialize the TPM, retain locality zero and leave the
I2C bus configured and idle. The Cr50 interrupt must be latched at
bit 28 of an AMD GPIO register. Confirm the wiring and address map
against the mainboard device tree and the SoC register definitions.
Using a register address from a different board can prevent boot.

Use an X64 UefiPayloadPkg revision containing Cr50I2cLib and the CBT2
importer. Pin the reviewed revision with EDK2_TAG_OR_REV. The default
payload revision may predate this feature. Use a fresh build directory
when changing revisions. The payload build checks for CR50_TCG2 support
before compiling.

## Configuration

Start with the board's normal defconfig and a matching coreboot cross
toolchain. Enable these settings in menuconfig or the defconfig.

```text
CONFIG_PAYLOAD_EDK2=y
CONFIG_EDK2_UEFIPAYLOAD=y
CONFIG_EDK2_RELEASE=y
CONFIG_TPM_MEASURED_BOOT=y
CONFIG_TPM_LOG_TPM2=y
CONFIG_TPM_HASH_SHA256=y
CONFIG_EDK2_CR50_TCG2=y
```

Set EDK2_CR50_I2C_BASE to the physical base address of the controller
selected by DRIVER_TPM_I2C_BUS. Set EDK2_CR50_IRQ_REG to the physical
register address of the interrupt pin. Both are hexadecimal addresses.
The seven-bit slave address comes from DRIVER_TPM_I2C_ADDR. The new
option excludes EDK2_DISABLE_TPM. Run `make olddefconfig` and check
the resulting settings before running `make`.

## What a verifier can establish

Coreboot extends its early measurements once. The payload imports
those events, measures EFI images and exposes a SHA-256 event log.
An EFI loader must request the log before leaving boot services.
Linux needs EFI support, the Cr50 driver and securityfs.

On a cold boot, read `/sys/kernel/security/tpm0/binary_bios_measurements`.
Require the expected early events in order, EFI application events
and separators. Replay the log, including final events, against the
SHA-256 bank. Later firmware extensions can change PCR 2 after the
coreboot handoff. A missing log or mismatched replay is a failure.

For independent verification, compare the digests with an approved
build and boot policy. Use the actual measured CBFS representation
and the PE/COFF image hashing rules for EFI applications. Authenticate
PCRs with a fresh nonce and a TPM quote under a previously enrolled
attestation key. Keep reference values and the verifier outside the
machine being checked. Local sysfs values alone cannot authenticate
a running machine.

A writable first measuring stage can report expected measurements
while executing different code. Assess firmware write protection and
the hardware root of trust separately. This option enables measurement
and leaves boot enforcement, key provisioning and recovery policy to
the platform owner.
