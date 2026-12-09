#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include <stdexcept>
#include <cmath>

#include "Node.hpp"
#include "Component.hpp"
#include "VoltageSource.hpp"
#include "CurrentSource.hpp"
#include "Resistor.hpp"

#include "Network.hpp"
#include "VoltageDivider.hpp"
#include "CurrentDivider.hpp"
#include "PracticalVsCircuit.hpp"

const double THRESHOLD = 1e-9;

bool compare_double(double val1, double val2)
{
  double diff = std::abs(val1 - val2);
  return (diff <= THRESHOLD);
}

// VoltageSource class unit tests
TEST_CASE("Network: Test VoltageSource", "[network]")
{
  VoltageSource vs;

  // test inherited behavior
  REQUIRE(vs.get_node_a() == nullptr);
  REQUIRE(vs.get_node_b() == nullptr);

  Node *node1ptr = new Node();
  Node *node2ptr = new Node();
  REQUIRE_NOTHROW(vs.set_node_a(node1ptr));
  REQUIRE_NOTHROW(vs.set_node_b(node2ptr));
  REQUIRE(vs.get_node_a() == node1ptr);
  REQUIRE(vs.get_node_b() == node2ptr);
  REQUIRE(compare_double(vs.get_voltage(), 0));

  // test source voltage, should start as 0 from Component default
  double voltage = 3.3;
  REQUIRE(compare_double(vs.get_voltage(), 0));
  vs.set_value(voltage);
  // source voltage should be independent of node voltages
  REQUIRE(compare_double(vs.get_voltage(), voltage));

  // construct with pointers, test that source voltage is separate from terminal voltages
  double v1 = 5.2, v2 = 1.3;
  node1ptr->set_voltage(v1);
  node2ptr->set_voltage(v2);
  VoltageSource vs2(node1ptr, node2ptr);
  REQUIRE(compare_double(vs2.get_voltage(), 0));
  vs2.set_value(-voltage);
  REQUIRE(compare_double(vs2.get_voltage(), -voltage));

  delete node1ptr;
  delete node2ptr;
}

// CurrentSource class unit tests
TEST_CASE("Network: Test CurrentSource", "[network]")
{
  // test inherited behavior
  CurrentSource cs;

  REQUIRE(cs.get_node_a() == nullptr);
  REQUIRE(cs.get_node_b() == nullptr);
  REQUIRE_THROWS_AS(cs.get_voltage(), std::logic_error);

  Node *node1ptr = new Node();
  Node *node2ptr = new Node();
  REQUIRE_NOTHROW(cs.set_node_a(node1ptr));
  REQUIRE_NOTHROW(cs.set_node_b(node2ptr));
  REQUIRE(cs.get_node_a() == node1ptr);
  REQUIRE(cs.get_node_b() == node2ptr);
  REQUIRE(compare_double(cs.get_voltage(), 0));

  // test source current, should start as 0 from Component default
  double current = 3.3;
  REQUIRE(compare_double(cs.get_current(), 0));
  cs.set_value(current);
  REQUIRE(compare_double(cs.get_current(), current));

  // construct with pointers, test current and voltage
  double v1 = 5.2, v2 = 1.3;
  node1ptr->set_voltage(v1);
  node2ptr->set_voltage(v2);
  CurrentSource cs2(node1ptr, node2ptr);
  REQUIRE(compare_double(cs2.get_current(), 0));
  cs2.set_value(-current);
  REQUIRE(compare_double(cs2.get_voltage(), v2 - v1));
  REQUIRE(compare_double(cs2.get_current(), -current));

  delete node1ptr;
  delete node2ptr;
}

// Resistor class unit tests
TEST_CASE("Network: Test Resistor", "[network]")
{
  // test inheritance
  Resistor r;

  REQUIRE(r.get_node_a() == nullptr);
  REQUIRE(r.get_node_b() == nullptr);
  REQUIRE_THROWS_AS(r.get_voltage(), std::logic_error);

  Node *node1ptr = new Node();
  Node *node2ptr = new Node();
  REQUIRE_NOTHROW(r.set_node_a(node1ptr));
  REQUIRE_NOTHROW(r.set_node_b(node2ptr));
  REQUIRE(r.get_node_a() == node1ptr);
  REQUIRE(r.get_node_b() == node2ptr);
  REQUIRE(compare_double(r.get_voltage(), 0));

  // test resistance, should start as 0 from Component default
  double resistance = 590;
  REQUIRE(compare_double(r.get_value(), 0));
  r.set_value(0); // 0 resistance is allowed
  r.set_value(resistance);
  REQUIRE(compare_double(r.get_value(), resistance));

  // test negative resistance
  REQUIRE_THROWS_AS(r.set_value(-resistance), std::invalid_argument);

  // test current
  double v1 = 5.2, v2 = 1.3;
  node1ptr->set_voltage(v1);
  node2ptr->set_voltage(v2);
  REQUIRE(compare_double(r.get_current(), (v2 - v1) / resistance));

  // test get_current throws
  r.set_node_a(nullptr);
  // node a nullptr
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);
  r.set_node_b(nullptr);
  // both nodes nullptr
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);
  r.set_node_a(node1ptr);
  // node b still nullptr
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);
  r.set_node_b(node2ptr);
  // valid
  REQUIRE(compare_double(r.get_current(), (v2 - v1) / resistance));
  // div by 0
  r.set_value(0);
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);

  delete node1ptr;
  delete node2ptr;
}

// General unit tests of overriding and dynamic binding
TEST_CASE("Network: Test overriding and dynamic binding", "[network]")
{
  Component c;
  Resistor r;
  Component *c_ptr = new Resistor();

  REQUIRE_NOTHROW(c.set_value(-1));
  REQUIRE_THROWS_AS(r.set_value(-1), std::invalid_argument);
  REQUIRE_THROWS_AS(c_ptr->set_value(-1), std::invalid_argument);

  c.set_value(0);
  r.set_value(0);
  c_ptr->set_value(0);
  REQUIRE_NOTHROW(c.get_current());
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);
  REQUIRE_THROWS_AS(c_ptr->get_current(), std::logic_error);

  double val = 0.1;
  Component c_base(val);
  VoltageSource vs(val);
  CurrentSource cs(val);
  Component *c_ptr1 = new VoltageSource(val);
  Component *c_ptr2 = new CurrentSource(val);

  REQUIRE(compare_double(c_base.get_current(), 0.0));
  REQUIRE(compare_double(vs.get_current(), 0.0));
  REQUIRE(compare_double(cs.get_current(), val));
  REQUIRE(compare_double(c_ptr1->get_current(), 0.0));
  REQUIRE(compare_double(c_ptr2->get_current(), val));

  REQUIRE_THROWS_AS(c_base.get_voltage(), std::logic_error);
  REQUIRE(compare_double(vs.get_voltage(), val));
  REQUIRE_THROWS_AS(cs.get_voltage(), std::logic_error);
  REQUIRE(compare_double(c_ptr1->get_voltage(), val));
  REQUIRE_THROWS_AS(c_ptr2->get_voltage(), std::logic_error);

  delete c_ptr;
  delete c_ptr1;
  delete c_ptr2;
}

// VoltageDivider tests
TEST_CASE("Network: Test VoltageDivider", "[network]")
{
  double res[] = {200, 400};
  VoltageDivider div(6, res, 2);

  // check the initial circuit
  REQUIRE(div.get_num_resistors() == 2);
  REQUIRE(div.get_num_nodes() == 3);
  REQUIRE(div.get_num_components() == 3);
  REQUIRE(compare_double(div.get_source_voltage(), 6));
  REQUIRE(compare_double(div.get_resistance(0), 200));
  REQUIRE(compare_double(div.get_resistance(1), 400));
  REQUIRE(compare_double(div.get_loop_current(), 0.01));
  REQUIRE(compare_double(div.get_resistor_voltage(0), 2));
  REQUIRE(compare_double(div.get_resistor_voltage(1), 4));
  REQUIRE(compare_double(div.get_node_voltage(0), 0));
  REQUIRE(compare_double(div.get_node_voltage(1), 6));
  REQUIRE(compare_double(div.get_node_voltage(2), 4));

  // change the source and resistance
  div.set_source_voltage(12);
  REQUIRE(compare_double(div.get_loop_current(), 0.02));
  REQUIRE(compare_double(div.get_resistor_voltage(0), 4));
  REQUIRE(compare_double(div.get_node_voltage(2), 8));
  div.set_resistance(0, 400);
  REQUIRE(compare_double(div.get_resistance(0), 400));
  REQUIRE(compare_double(div.get_loop_current(), 0.015));
  REQUIRE(compare_double(div.get_resistor_voltage(0), 6));
  REQUIRE(compare_double(div.get_resistor_voltage(1), 6));

  // invalid arguments and indexes
  REQUIRE_THROWS_AS(VoltageDivider(6, res, 0), std::invalid_argument);
  double bad_res[] = {-200, 400};
  REQUIRE_THROWS_AS(VoltageDivider(6, bad_res, 2), std::invalid_argument);
  REQUIRE_THROWS_AS(div.get_resistance(-1), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistance(2), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistor_voltage(-1), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistor_voltage(2), std::out_of_range);
  REQUIRE_THROWS_AS(div.set_resistance(-1, 100), std::out_of_range);
  REQUIRE_THROWS_AS(div.set_resistance(2, 100), std::out_of_range);
  REQUIRE_THROWS_AS(div.set_resistance(0, -1), std::invalid_argument);
  REQUIRE(compare_double(div.get_resistance(0), 400));

  // one resistor and a zero resistance in series
  double single[] = {300};
  VoltageDivider one(6, single, 1);
  REQUIRE(compare_double(one.get_loop_current(), 0.02));
  REQUIRE(compare_double(one.get_resistor_voltage(0), 6));
  div.set_resistance(0, 0);
  REQUIRE(compare_double(div.get_resistor_voltage(0), 0));
  REQUIRE(compare_double(div.get_loop_current(), 0.03));
}

// CurrentDivider tests
TEST_CASE("Network: Test CurrentDivider", "[network]")
{
  double res[] = {15000, 75000};
  CurrentDivider div(0.006, res, 2);

  // check the initial circuit
  REQUIRE(div.get_num_resistors() == 2);
  REQUIRE(div.get_num_nodes() == 2);
  REQUIRE(div.get_num_components() == 3);
  REQUIRE(compare_double(div.get_source_current(), 0.006));
  REQUIRE(compare_double(div.get_resistance(0), 15000));
  REQUIRE(compare_double(div.get_resistance(1), 75000));
  REQUIRE(compare_double(div.get_resistor_voltage(), 75));
  REQUIRE(compare_double(div.get_resistor_current(0), 0.005));
  REQUIRE(compare_double(div.get_resistor_current(1), 0.001));
  REQUIRE(compare_double(div.get_node_voltage(0), 0));
  REQUIRE(compare_double(div.get_node_voltage(1), 75));

  // change the source and resistance
  div.set_source_current(0.012);
  REQUIRE(compare_double(div.get_resistor_voltage(), 150));
  REQUIRE(compare_double(div.get_resistor_current(0), 0.010));
  div.set_resistance(1, 15000);
  REQUIRE(compare_double(div.get_resistance(1), 15000));
  REQUIRE(compare_double(div.get_resistor_voltage(), 90));
  REQUIRE(compare_double(div.get_resistor_current(0), 0.006));
  REQUIRE(compare_double(div.get_resistor_current(1), 0.006));

  // invalid arguments and indexes
  REQUIRE_THROWS_AS(CurrentDivider(0.006, res, 0), std::invalid_argument);
  double bad_res[] = {15000, -75000};
  REQUIRE_THROWS_AS(CurrentDivider(0.006, bad_res, 2), std::invalid_argument);
  REQUIRE_THROWS_AS(div.get_resistance(-1), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistance(2), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistor_current(-1), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistor_current(2), std::out_of_range);
  REQUIRE_THROWS_AS(div.set_resistance(-1, 100), std::out_of_range);
  REQUIRE_THROWS_AS(div.set_resistance(2, 100), std::out_of_range);
  REQUIRE_THROWS_AS(div.set_resistance(0, -1), std::invalid_argument);
  REQUIRE(compare_double(div.get_resistance(0), 15000));

  // one resistor and a short circuit
  double single[] = {1000};
  CurrentDivider one(0.006, single, 1);
  REQUIRE(compare_double(one.get_resistor_voltage(), 6));
  REQUIRE(compare_double(one.get_resistor_current(0), 0.006));
  div.set_resistance(0, 0);
  REQUIRE(compare_double(div.get_resistor_voltage(), 0));
  REQUIRE(compare_double(div.get_resistor_current(1), 0));
  REQUIRE_THROWS_AS(div.get_resistor_current(0), std::logic_error);
}

// PracticalVsCircuit tests
TEST_CASE("Network: Test PracticalVsCircuit", "[network]")
{
  PracticalVsCircuit circuit(12, 1000, 2000);

  // check the initial terminal voltage and load power
  REQUIRE(circuit.get_num_resistors() == 2);
  REQUIRE(compare_double(circuit.get_source_voltage(), 8));
  REQUIRE(compare_double(circuit.get_load_power(), 0.032));
  circuit.set_load(3000);
  REQUIRE(compare_double(circuit.get_source_voltage(), 9));
  REQUIRE(compare_double(circuit.get_load_power(), 0.027));

  // maximum power when load resistance matches source resistance
  REQUIRE(circuit.maximum_power_transfer(1000));
  REQUIRE(compare_double(circuit.get_resistance(1), 1000));
  REQUIRE(compare_double(circuit.get_load_power(), 0.036));
  REQUIRE_FALSE(circuit.maximum_power_transfer(2000));
  REQUIRE(compare_double(circuit.get_resistance(1), 2000));
  REQUIRE(compare_double(circuit.get_load_power(), 0.032));

  // inherited setters must use the ideal source voltage
  circuit.set_source_voltage(24);
  REQUIRE(compare_double(circuit.get_source_voltage(), 16));
  circuit.set_load(1000);
  REQUIRE(compare_double(circuit.get_source_voltage(), 12));
  REQUIRE(compare_double(circuit.get_load_power(), 0.144));

  // negative resistance is not allowed
  REQUIRE_THROWS_AS(PracticalVsCircuit(12, -1000, 2000), std::invalid_argument);
  REQUIRE_THROWS_AS(PracticalVsCircuit(12, 1000, -2000), std::invalid_argument);
  REQUIRE_THROWS_AS(circuit.set_load(-1), std::invalid_argument);
  REQUIRE_THROWS_AS(circuit.maximum_power_transfer(-1), std::invalid_argument);
}

TEST_CASE("Network: Test PracticalVsCircuit binding", "[network]")
{
  VoltageDivider *ptr = new PracticalVsCircuit(12, 1000, 2000);

  // dynamic binding calls the derived version, static binding calls the base version
  double terminal_voltage = ptr->get_source_voltage();
  double ideal_voltage = ptr->VoltageDivider::get_source_voltage();
  delete ptr;
  REQUIRE(compare_double(terminal_voltage, 8));
  REQUIRE(compare_double(ideal_voltage, 12));

  Network *net = new PracticalVsCircuit(12, 1000, 2000);
  double node_voltage = net->get_node_voltage(2);
  delete net;
  REQUIRE(compare_double(node_voltage, 8));

  // virtual methods work through both a base reference and pointer
  Resistor r;
  Component &ref = r;
  Component *r_ptr = &r;
  REQUIRE_THROWS_AS(ref.set_value(-1), std::invalid_argument);
  REQUIRE_THROWS_AS(r_ptr->set_value(-1), std::invalid_argument);
}







TEST_CASE("checkoff: swapping 2 of them", "[network]")
{
  double res[] = {100, 200, 300, 400};
  VoltageDivider div(20, res, 4);

  // save the values before we swap them
  double v3 = div.get_resistor_voltage(2);
  double v4 = div.get_resistor_voltage(3);
  double n2 = div.get_node_voltage(2);
  double n3 = div.get_node_voltage(3);
  double n4 = div.get_node_voltage(4);
  double current = div.get_loop_current();

  // swap the first 2 resistors
  div.set_resistance(0, 200);
  div.set_resistance(1, 100);

  // make sure these values didn't change
  REQUIRE(compare_double(v3, div.get_resistor_voltage(2)));
  REQUIRE(compare_double(v4, div.get_resistor_voltage(3)));
  REQUIRE(compare_double(n3, div.get_node_voltage(3)));
  REQUIRE(compare_double(n4, div.get_node_voltage(4)));
  REQUIRE(compare_double(current, div.get_loop_current()));

  // node 2 should change
  REQUIRE_FALSE(compare_double(n2, div.get_node_voltage(2)));
}





class Potentiometer : public VoltageDivider {
private:
  double total_res; 

public:
  Potentiometer(double vs, double rt, double k) : VoltageDivider(vs, std::vector<double>{(1 - k) * rt, k * rt}.data(), 2)
  // vs is source voltage
  // rt is total resistance
  // k is the potentiometer wiper position
  
  // voltage divider with 2 resistors
  // (1 - k) * rt for top resistor
  // k * rt for bottom resistor
  {
      total_res = rt;
  }

  void set_wiper(double k)
  {
    if ( k < 0 || k > 1 ) {
      throw std::invalid_argument("invalid wiper position");
    }

    // change both resistances as the wiper is moving
    if ( k == 1 ) { 
      // check the edge case of 1, bottom resistor gets all of it
      set_resistance( 1, k * total_res );
      set_resistance( 0, 0 );

    } else { 
      // this is the normal case, calc each resistor
      set_resistance( 0, (1 - k) * total_res );
      set_resistance( 1, k * total_res );
    }
  }

  double get_output_voltage() const
  {
    return get_resistor_voltage(1);
  }
};


//Part C
TEST_CASE("Checkoff 10 Task C: Potentiometer", "[checkoff]") {
  Potentiometer pot(10.0, 10000, 0.25);
  REQUIRE(std::abs(pot.get_output_voltage() - 2.5) < 1e-9);
  pot.set_wiper(0.6);
  REQUIRE(std::abs(pot.get_output_voltage() - 6.0) < 1e-9);
  REQUIRE(std::abs(pot.get_loop_current() - 0.001) < 1e-9);
  pot.set_wiper(1.0);
  REQUIRE(std::abs(pot.get_output_voltage() - 10.0) < 1e-9);
}
