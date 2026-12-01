
#ifndef _vice_uscita_audio_h
#define _vice_uscita_audio_h

#include "soundtypes.h"
#ifndef USCITA_AUDIO_BANCO
#include <circle/machineinfo.h>
#endif
















static inline bool uscita_audio_ha_il_jack(TMachineModel modello) {
#if RASPPI >= 5
  (void) modello;
  return false;
#else
  switch (modello) {
  case MachineModel400:
  case MachineModelCM4:
  case MachineModelCM4S:
  case MachineModelCM3:
  case MachineModelCM3Plus:
  case MachineModelCM0:
  case MachineModelCM:
  case MachineModelZero:
  case MachineModelZeroW:
  case MachineModelZero2W:
    return false;
  default:
    return true;
  }
#endif
}

static inline TVCHIQSoundDestination uscita_audio_vera(
    TVCHIQSoundDestination chiesta, TMachineModel modello) {
  if (chiesta == VCHIQSoundDestinationHeadphones &&
      !uscita_audio_ha_il_jack(modello)) {
    return VCHIQSoundDestinationAuto;
  }
  return chiesta;
}

#endif
