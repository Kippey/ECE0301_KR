#include "PracticalVsCircuit.hpp"
#include <vector>
#include <cmath>

PracticalVsCircuit::PracticalVsCircuit(double vs, double rs, double rl)
    : VoltageDivider(vs, std::vector<double>{rs, rl}.data(), 2)
{
}

double PracticalVsCircuit::get_source_voltage() const
{
  // ideal source voltage minus the drop across Rs
  return VoltageDivider::get_source_voltage() - get_resistor_voltage(0);
}

void PracticalVsCircuit::set_load(double rl)
{
  set_resistance(1, rl); // resistor 1 is the load
}

double PracticalVsCircuit::get_load_power() const
{
  double voltage = get_resistor_voltage(1);
  return voltage * voltage / get_resistance(1); // P = V^2 / R
}

bool PracticalVsCircuit::maximum_power_transfer(double rl)
{
  set_load(rl);

  // theoretical max power uses the ideal source voltage
  double vs = VoltageDivider::get_source_voltage();
  double rs = get_resistance(0);
  double max_power = vs * vs / (4 * rs);
  return std::abs(get_load_power() - max_power) <= 1e-9; // allow a small difference
}
