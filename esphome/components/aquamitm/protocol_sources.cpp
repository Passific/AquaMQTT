// Keep codec sources aligned with Factory.h: AUTO enables runtime detection; fixed modes include one version.
#if defined(AQUAMITM_PROTOCOL_AUTO) || defined(AQUAMITM_PROTOCOL_LEGACY)
#include "protocol/src/message/legacy/ErrorMessage.cpp"
#include "protocol/src/message/legacy/HMIMessage.cpp"
#include "protocol/src/message/legacy/MainEnergyMessage.cpp"
#include "protocol/src/message/legacy/MainStatusMessage.cpp"
#endif

#if defined(AQUAMITM_PROTOCOL_AUTO) || defined(AQUAMITM_PROTOCOL_NEXT)
#include "protocol/src/message/next/ErrorMessage.cpp"
#include "protocol/src/message/next/HMIMessage.cpp"
#include "protocol/src/message/next/MainEnergyMessage.cpp"
#include "protocol/src/message/next/MainStatusMessage.cpp"
#endif

#if defined(AQUAMITM_PROTOCOL_AUTO) || defined(AQUAMITM_PROTOCOL_ODYSSEE)
#include "protocol/src/message/odyssee/ErrorMessage.cpp"
#include "protocol/src/message/odyssee/ExtraMessage.cpp"
#include "protocol/src/message/odyssee/HMIMessage.cpp"
#include "protocol/src/message/odyssee/MainEnergyMessage.cpp"
#include "protocol/src/message/odyssee/MainStatusMessage.cpp"
#endif

#include "protocol/src/buffer/FrameBuffer.cpp"
#include "protocol/src/state/DHWState.cpp"
#include "protocol/src/state/HMIStateProxy.cpp"
#include "protocol/src/state/MainStateProxy.cpp"
#include "protocol/src/task/ControllerTask.cpp"
#include "protocol/src/task/HMITask.cpp"
#include "protocol/src/task/ListenerTask.cpp"
