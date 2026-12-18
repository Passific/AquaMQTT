#ifndef AQUAMITM_MODES_H
#define AQUAMITM_MODES_H

namespace aquamitm::config {
enum EOperationMode {
  /**
  *  AquaMITM is acting as Listener and is connected to a single physical one-wire USART instance:
   * - Reads traffic from the HMI and MAIN Controller
   * - Parses DHW messages and exposes their values to Home Assistant
   */
  LISTENER,

  /**
  * AquaMITM is acting as Man-In-The-Middle and is connected to two physical one-wire USART instances:
   * - Forwards data from the HMI Controller to the MAIN Controller
   * - Forwards data from the MAIN Controller to the HMI Controller
   * - Possibility to overwrite dedicated fields in the messages from HMI to Main Controller
   * - Parses DHW messages and exposes controls to Home Assistant
   */
  MITM,
};
}

#endif  // AQUAMITM_MODES_H
