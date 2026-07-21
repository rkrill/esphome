#include "newkaku_protocol.h"
#include "esphome/core/log.h"

namespace esphome {
    namespace remote_base {

        static const char* const TAG = "remote.newkaku";

        // One "bit" -> mark(T), space(T or 5T), mark(T), space(5T or T) -- bit then complement
        void NewKakuProtocol::encode_bit_(RemoteTransmitData* dst, bool bit) const {
            if (bit) {
                dst->item(T_, 5 * T_);   // "1" half
                dst->item(T_, T_);       // complement
            }
            else {
                dst->item(T_, T_);       // "0" half
                dst->item(T_, 5 * T_);   // complement
            }
        }

        bool NewKakuProtocol::expect_bit_(RemoteReceiveData& src, bool* out_bit) const {
            if (src.peek_item(T_, 5 * T_)) {
                src.advance(2);
                if (!src.expect_item(T_, T_)) return false;
                *out_bit = true;
                return true;
            }
            if (src.peek_item(T_, T_)) {
                src.advance(2);
                if (!src.expect_item(T_, 5 * T_)) return false;
                *out_bit = false;
                return true;
            }
            return false;
        }

        void NewKakuProtocol::encode_start_(RemoteTransmitData* dst) const {
            dst->item(T_, 10 * T_);  // preamble: short mark, long space - tune from capture
        }

        bool NewKakuProtocol::expect_start_(RemoteReceiveData& src) const {
            return src.expect_item(T_, 10 * T_);
        }

        void NewKakuProtocol::encode(RemoteTransmitData* dst, const NewKakuData& data) {
            dst->set_carrier_frequency(0);  // OOK, no carrier
            encode_start_(dst);

            for (int8_t i = 25; i >= 0; i--)
                encode_bit_(dst, (data.address >> i) & 1);

            encode_bit_(dst, data.group);
            encode_bit_(dst, data.has_dim ? true : data.state);  // dim-flag bit semantics per spec

            for (int8_t i = 3; i >= 0; i--)
                encode_bit_(dst, (data.unit >> i) & 1);

            if (data.has_dim) {
                for (int8_t i = 3; i >= 0; i--)
                    encode_bit_(dst, (data.dim_level >> i) & 1);
            }
        }

        optional<NewKakuData> NewKakuProtocol::decode(RemoteReceiveData src) {
            NewKakuData out{};
            if (!expect_start_(src)) return {};

            out.address = 0;
            for (uint8_t i = 0; i < 26; i++) {
                bool bit;
                if (!expect_bit_(src, &bit)) return {};
                out.address = (out.address << 1) | bit;
            }

            bool bit;
            if (!expect_bit_(src, &bit)) return {};
            out.group = bit;
            if (!expect_bit_(src, &bit)) return {};
            out.has_dim = bit;  // per NewKaku spec this position flags dim vs on/off
            out.state = bit;

            out.unit = 0;
            for (uint8_t i = 0; i < 4; i++) {
                if (!expect_bit_(src, &bit)) return {};
                out.unit = (out.unit << 1) | bit;
            }

            if (out.has_dim) {
                out.dim_level = 0;
                for (uint8_t i = 0; i < 4; i++) {
                    if (!expect_bit_(src, &bit)) return {};
                    out.dim_level = (out.dim_level << 1) | bit;
                }
            }
            return out;
        }

        void NewKakuProtocol::dump(const NewKakuData& data) {
            ESP_LOGD(TAG, "Received NewKaku: address=0x%07" PRIX32 ", unit=%u, group=%s, state=%s%s", data.address, data.unit,
                ONOFF(data.group), ONOFF(data.state),
                data.has_dim ? (", dim=" + to_string(data.dim_level)).c_str() : "");
        }

    }  // namespace remote_base
}  // namespace esphome