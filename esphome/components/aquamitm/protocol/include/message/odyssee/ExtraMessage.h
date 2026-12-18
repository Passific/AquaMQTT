#ifndef AQUAMITM_EXTRAMESSAGE_ODYSSEE_H
#define AQUAMITM_EXTRAMESSAGE_ODYSSEE_H

#include <set>

#include "message/IExtraMessage.h"

namespace aquamitm::message::odyssee {
class ExtraMessage : public IExtraMessage {
 public:
  explicit ExtraMessage(uint8_t *data, const uint8_t *previous);

  ~ExtraMessage() override = default;

  uint8_t getLength() override;

  uint16_t getAttr(EXTRA_ATTR_U16 attr) override;
  uint32_t getAttr(EXTRA_ATTR_U32 attr) override;
  float getAttr(EXTRA_ATTR_FLOAT attr) override;

  bool hasAttr(EXTRA_ATTR_U16 attr) const override;
  bool hasAttr(EXTRA_ATTR_U32 attr) const override;
  bool hasAttr(EXTRA_ATTR_FLOAT attr) const override;

  bool hasChanged(EXTRA_ATTR_U16 attr) const override;
  bool hasChanged(EXTRA_ATTR_U32 attr) const override;
  bool hasChanged(EXTRA_ATTR_FLOAT attr) const override;

 private:
  void compareWith(const uint8_t *data);

  bool mCreatedWithoutPrevious;
  uint8_t *mData;

  std::set<EXTRA_ATTR_U16> mHasChangedU16;
  std::set<EXTRA_ATTR_U32> mHasChangedU32;
  std::set<EXTRA_ATTR_FLOAT> mHasChangedFloat;
};

}  // namespace aquamitm::message::odyssee

#endif  // AQUAMITM_EXTRAMESSAGE_ODYSSEE_H
