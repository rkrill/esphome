#pragma once

#include "esphome/core/component.h"
#include "remote_base.h"

namespace esphome {
    namespace remote_base {

        struct NewKakuData {
            uint32_t address;    // 26-bit address
            uint8_t unit;        // 4-bit unit/channel code
            bool group;          // group-command bit
            bool state;          // on/off (ignored if has_dim)
            bool has_dim;         // true = dim-level command instead of on/off
            uint8_t dim_level;    // 0-15, only used if has_dim

            bool operator==(const NewKakuData& rhs) const {
                return address == rhs.address && unit == rhs.unit && group == rhs.group &&
                    state == rhs.state && has_dim == rhs.has_dim && dim_level == rhs.dim_level;
            }
        };

        class NewKakuProtocol : public RemoteProtocol<NewKakuData> {
        public:
            void encode(RemoteTransmitData* dst, const NewKakuData& data) override;
            optional<NewKakuData> decode(RemoteReceiveData src) override;
            void dump(const NewKakuData& data) override;

        protected:
            // Base timing unit (µs) - tune to your measured CC1101/RMT captures
            static constexpr uint32_t T_ = 260;

            // One logical bit = two mark/space pairs (bit, then its complement)
            void encode_bit_(RemoteTransmitData* dst, bool bit) const;
            bool expect_bit_(RemoteReceiveData& src, bool* out_bit) const;

            void encode_start_(RemoteTransmitData* dst) const;
            bool expect_start_(RemoteReceiveData& src) const;
        };

        DECLARE_REMOTE_PROTOCOL(NewKaku)

        template<typename... Ts> class NewKakuAction : public RemoteTransmitterActionBase<Ts...> {
        public:
            TEMPLATABLE_VALUE(uint32_t, address)
                TEMPLATABLE_VALUE(uint8_t, unit)
                TEMPLATABLE_VALUE(bool, group)
                TEMPLATABLE_VALUE(bool, state)
                TEMPLATABLE_VALUE(bool, has_dim)
                TEMPLATABLE_VALUE(uint8_t, dim_level)

                void encode(RemoteTransmitData* dst, Ts... x) override {
                NewKakuData data{};
                data.address = this->address_.value(x...);
                data.unit = this->unit_.value(x...);
                data.group = this->group_.value(x...);
                data.state = this->state_.value(x...);
                data.has_dim = this->has_dim_.value(x...);
                data.dim_level = this->dim_level_.value(x...);
                NewKakuProtocol().encode(dst, data);
            }
        };

    }  // namespace remote_base
}  // namespace esphome