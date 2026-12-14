meta:
  id: revolutionary_slot_v1
  endian: le
  title: Revolutionary RVSL framing v1 (Village 1/3/4/5/6/7, ALDER1 or ALDER2)
doc: |
  CRC-32/ISO-HDLC covers bytes 0 through 19 followed by the body.
  Require EOF after body. Use the supplied validator for CRC and campaign rules.
  A Village body is canonical ASCII RV-VILLAGE 1 (legacy read), 3 (default
  staffing), 4 (managed workforce), 5 (shift), 6 (construction) or 7 (residents).
  Version 3 adds a carried stock row and each member's issued allocation.
  Version 4 adds a target to each building row and a LABOR 136 permutation
  row after all buildings. Version 5 adds WATCH. Versions 6 and 7 include
  HOME and SITEPOSE. Version 7 adds RESIDENTS after the labor register.
  Versions 6 and 7 require the current native validator.
  ALDER1 is an ASCII story header followed by one complete generation-1 RVSL
  record containing Village 3 through 7. Its body is therefore not entirely text.
  ALDER2 adds recovery state and an inner ALDER1 record. Native StoryCodec
  validation is required. Parsing this framing alone never certifies a save.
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
