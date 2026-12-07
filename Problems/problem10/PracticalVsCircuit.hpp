#ifndef PRACTICAL_VS_CIRCUIT_HPP
#define PRACTICAL_VS_CIRCUIT_HPP

#include "VoltageDivider.hpp"

class PracticalVsCircuit : public VoltageDivider
{
public:
  PracticalVsCircuit(double vs, double rs, double rl);
  virtual double get_source_voltage() const override final;
  void set_load(double rl);
  double get_load_power() const;
  bool maximum_power_transfer(double rl);
};

#endif
