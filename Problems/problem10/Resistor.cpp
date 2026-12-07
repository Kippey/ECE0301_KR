#include "Resistor.hpp"
#include <stdexcept>

void Resistor::set_value(double r)
{
  // resistance doesn't go negative
  if (r < 0)
  {
    throw std::invalid_argument("Resistance cannot be negative");
  }

  Component::set_value(r); // we use component set_value because we are overriding it
}

double Resistor::get_current() const
{
  if (get_value() == 0)
  { // stop division by 0
    throw std::logic_error("Resistance cannot be zero when calculating current");
  }

  // ohm's law (I = V / R)
  return get_voltage() / get_value();
}
