#include <Arduboy2.h>
#include <EEPROM.h>
#include <string.h>
#include "save.h"

SaveData save;

void saveLoad() {
  eeprom_read_block(&save, (const void*)SAVE_ADDR, sizeof(save));
  if (save.magic[0] == 'D' && save.magic[1] == 'R') return;
  memset(&save, 0, sizeof(save));
  save.magic[0] = 'D';
  save.magic[1] = 'R';
  saveWrite();
}

void saveWrite() { eeprom_update_block(&save, (void*)SAVE_ADDR, sizeof(save)); }
