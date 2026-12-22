#ifndef LOUIS_RCTRAIN_H
#define LOUIS_RCTRAIN_H

// IR Remote button command codes (NEC protocol - IRremote v4.x)
// These come from IrReceiver.decodedIRData.command

// Number buttons (from your earlier test — adjust if any differ)
#define IR_CMD_0   0x19
#define IR_CMD_1   0x45
#define IR_CMD_2   0x46
#define IR_CMD_3   0x47
#define IR_CMD_4   0x44
#define IR_CMD_5   0x40
#define IR_CMD_6   0x43
#define IR_CMD_7   0x07
#define IR_CMD_8   0x15
#define IR_CMD_9   0x09

// Special buttons
#define IR_CMD_STAR   0x16   // *
#define IR_CMD_HASH   0x0D   // #

// Direction / navigation buttons
#define IR_CMD_UP     0x18
#define IR_CMD_DOWN   0x52
#define IR_CMD_LEFT   0x0B
#define IR_CMD_RIGHT  0x5A
#define IR_CMD_OK     0x1C

// Optional repeat code handling (IRremote internal repeat handling)
#define IR_CMD_REPEAT 0x00

#endif
