#include "CurrentDivider.hpp"
#include <stdexcept>

CurrentDivider::CurrentDivider(double c, double res[], int num_res)
    : Network(2, num_res < 1 ? 0 : num_res + 1)
{
  if (num_res < 1) {
    throw std::invalid_argument("At least one resistor is required");
  }

  // component 0 is the current source
  CurrentSource *cs = new CurrentSource();
  set_component(0, cs);
  set_component_value(0, c);
  connect_component_terminal_a(0, 0);
  connect_component_terminal_b(0, 1);

  // all resistors connect between the same two nodes
  for (int i = 0; i < num_res; i++) {
    int comp_idx = i + 1;
    Resistor *r = new Resistor();
    set_component(comp_idx, r);
    set_component_value(comp_idx, res[i]);
    connect_component_terminal_a(comp_idx, 0);
    connect_component_terminal_b(comp_idx, 1);
  }

  update_node_voltages();
}

int CurrentDivider::get_num_resistors() const
{
  return get_num_components() - 1;
}

double CurrentDivider::get_source_current() const
{
  return get_component_current(0);
}

double CurrentDivider::get_resistance(int idx) const
{
  check_resistor_idx(idx);
  return get_component_value(idx + 1);
}

double CurrentDivider::get_resistor_voltage() const
{
  return get_component_voltage(1);
}

double CurrentDivider::get_resistor_current(int idx) const
{
  check_resistor_idx(idx);
  return get_component_current(idx + 1);
}

void CurrentDivider::set_source_current(double c)
{
  set_component_value(0, c);
  update_node_voltages();
}

void CurrentDivider::set_resistance(int idx, double r)
{
  check_resistor_idx(idx);
  set_component_value(idx + 1, r);
  update_node_voltages();
}

void CurrentDivider::check_resistor_idx(int idx) const
{
  if (idx < 0 || idx >= get_num_resistors()) { // simple in range check
    throw std::out_of_range("Resistor index out of range");
  }
}

void CurrentDivider::update_node_voltages()
{
  double total_conductance = 0;
  for (int i = 0; i < get_num_resistors(); i++) {
    double r = get_resistance(i);

    // a short circuit makes the voltage across all resistors 0
    if (r == 0) {
      set_node_voltage(1, 0);
      return; // break function call early
    }
    total_conductance += 1.0 / r;
  }

  // equivalent parallel resistance (1 / sum of 1/R)
  double total_res = 1.0 / total_conductance;
  double voltage = get_source_current() * total_res; // ohm's law (V = IR)
  set_node_voltage(1, voltage);
}
