#ifndef PINJAMLAB_ROBOTIC_ARM_HPP
#define PINJAMLAB_ROBOTIC_ARM_HPP

#include "equipment.hpp"
#include <stdexcept>

namespace pinjamlab {

/**
 * @brief Concrete laboratory robotic arm equipment subclass.
 * Daily overdue fine: Rp 75,000/day.
 */
class RoboticArm : public Equipment {
private:
    int dof_;
    int payloadGrams_;

public:
    RoboticArm(AssetTag tag, std::string model, int dof = 6, int payloadGrams = 500)
        : Equipment(std::move(tag), std::move(model)),
          dof_(dof),
          payloadGrams_(payloadGrams) {
        if (dof_ <= 0) {
            throw std::invalid_argument("Degrees of freedom (DOF) must be strictly positive.");
        }
        if (payloadGrams_ <= 0) {
            throw std::invalid_argument("Payload (grams) must be strictly positive.");
        }
    }

    [[nodiscard]] int getDof() const noexcept { return dof_; }
    [[nodiscard]] int getPayloadGrams() const noexcept { return payloadGrams_; }

    [[nodiscard]] int dailyFine() const override {
        return 75000; // Rp 75,000 / day
    }

    [[nodiscard]] std::string categoryName() const override {
        return "RoboticArm";
    }
};

} // namespace pinjamlab

#endif // PINJAMLAB_ROBOTIC_ARM_HPP
