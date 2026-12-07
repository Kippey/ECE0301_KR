#include "VoltageDivider.hpp"
#include <stdexcept>

VoltageDivider::VoltageDivider(double v, double res[], int num_res)
    : Network(num_res < 1 ? 0 : num_res + 1, num_res < 1 ? 0 : num_res + 1)
{
  if (num_res < 1) {
    throw std::invalid_argument("At least one resistor is required");
  }

  // component 0 is the voltage source
  VoltageSource *vs = new VoltageSource();
  set_component(0, vs);
  set_component_value(0, v);
  connect_component_terminal_a(0, 0);
  connect_component_terminal_b(0, 1);

  // create and connect the resistors in series
  for (int i = 0; i < num_res; i++) {
    int comp_idx = i + 1;
    Resistor *r = new Resistor();
    set_component(comp_idx, r);
    set_component_value(comp_idx, res[i]);
    connect_component_terminal_b(comp_idx, comp_idx);

    // last resistor connects back to ground
    if (i == num_res - 1) {
      connect_component_terminal_a(comp_idx, 0);
    } else {
      connect_component_terminal_a(comp_idx, comp_idx + 1);
    }
  }

  update_node_voltages();
}

int VoltageDivider::get_num_resistors() const
{
  return get_num_components() - 1;
}

double VoltageDivider::get_source_voltage() const
{
  return get_component_value(0);
}

double VoltageDivider::get_resistance(int idx) const
{
  check_resistor_idx(idx);
  return get_component_value(idx + 1);
}

double VoltageDivider::get_resistor_voltage(int idx) const
{
  check_resistor_idx(idx);
  return get_component_voltage(idx + 1);
}

double VoltageDivider::get_loop_current() const
{
  // use a nonzero resistor to calculate the loop current
  for (int i = 0; i < get_num_resistors(); i++) {
    if (get_resistance(i) != 0) {
      return get_component_current(i + 1);
    }
  }
  throw std::logic_error("Total resistance is zero");
}

void VoltageDivider::set_source_voltage(double v)
{
  set_component_value(0, v);
  update_node_voltages();
}

void VoltageDivider::set_resistance(int idx, double r)
{
  check_resistor_idx(idx);
  set_component_value(idx + 1, r);
  update_node_voltages();
}

void VoltageDivider::check_resistor_idx(int idx) const
{
  if (idx < 0 || idx >= get_num_resistors()) { // simple in range check
    throw std::out_of_range("Resistor index out of range");
  }
}

void VoltageDivider::update_node_voltages()
{
  double total_res = 0;
  for (int i = 0; i < get_num_resistors(); i++) {
    total_res += get_resistance(i);
  }

  // use the ideal source value, even in derived classes
  double voltage = get_component_value(0);
  if (total_res == 0) {
    if (voltage != 0) {
      throw std::logic_error("Nonzero voltage across zero total resistance");
    }

    for (int i = 0; i < get_num_nodes(); i++) {
      set_node_voltage(i, 0);
    }

    return; // break function call early
  }

  double current = voltage / total_res;
  set_node_voltage(0, 0);

  // start at the grounded end and add each voltage drop
  double node_voltage = 0;
  for (int i = get_num_resistors() - 1; i >= 0; i--) {
    node_voltage += current * get_resistance(i);
    set_node_voltage(i + 1, node_voltage);
  }
  set_node_voltage(1, voltage);
}
