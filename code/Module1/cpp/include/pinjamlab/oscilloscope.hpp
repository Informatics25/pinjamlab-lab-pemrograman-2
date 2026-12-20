#ifndef PINJAMLAB_OSCILLOSCOPE_HPP
#define PINJAMLAB_OSCILLOSCOPE_HPP

#include "equipment.hpp"
#include <stdexcept>

namespace pinjamlab {

/**
 * @brief Concrete laboratory oscilloscope equipment subclass.
 * Daily overdue fine: Rp 60,000/day.
 */
class Oscilloscope : public Equipment {
private:
    int bandwidthMHz_;
    int channels_;

public:
    Oscilloscope(AssetTag tag, std::string model, int bandwidthMHz = 100, int channels = 4)
        : Equipment(std::move(tag), std::move(model)),
          bandwidthMHz_(bandwidthMHz),
          channels_(channels) {
        if (bandwidthMHz_ <= 0) {
            throw std::invalid_argument("Bandwidth (MHz) must be strictly positive.");
        }
        if (channels_ <= 0) {
            throw std::invalid_argument("Number of channels must be strictly positive.");
        }
    }

    [[nodiscard]] int getBandwidthMHz() const noexcept { return bandwidthMHz_; }
    [[nodiscard]] int getChannels() const noexcept { return channels_; }

    [[nodiscard]] int dailyFine() const override {
        return 60000; // Rp 60,000 / day
    }

    [[nodiscard]] std::string categoryName() const override {
        return "Oscilloscope";
    }
};

} // namespace pinjamlab

#endif // PINJAMLAB_OSCILLOSCOPE_HPP
