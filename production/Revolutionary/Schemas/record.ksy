meta:
  id: revolutionary_slot_v1
  endian: le
  title: Revolutionary RVSL framing v1 (Village 1/3 or ALDER1)
doc: |
  CRC-32/ISO-HDLC covers bytes 0 through 19 followed by the body.
  Require EOF after body. Use the supplied validator for CRC and campaign rules.
  A Village body is canonical ASCII RV-VILLAGE 1 (legacy read) or 3 (writer).
  Version 3 adds a carried stock row and each member's issued allocation.
  ALDER1 is an ASCII story header followed by one complete generation-1 RVSL
  record containing Village 3. Its body is therefore not entirely text.
  Payload schema versions do not change this binary framing version.
seq:
  - id: magic
    contents: [0x52, 0x56, 0x53, 0x4c]
  - id: version
    type: u4
    valid: 1
  - id: generation
    type: u8
    valid:
      min: 1
  - id: length
    type: u4
    valid:
      min: 1
      max: 8388608
  - id: crc32
    type: u4
  - id: body
    size: length
