/*
 * Copyright (c) 2024 - 2026 Chair for Design Automation, TUM
 * Copyright (c) 2025 - 2026 Munich Quantum Software Company GmbH
 * All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Licensed under the MIT License
 */

/**
 * @file test_parsing.cpp
 * @brief Test the functionality of parsing functions used by the debugger.
 */

#include "common/Span.hpp"
#include "common/parsing/AssertionParsing.hpp"
#include "common/parsing/CodePreprocessing.hpp"
#include "common/parsing/ParsingError.hpp"
#include "ir/operations/IfElseOperation.hpp"

#include <cstddef>
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace mqt::debugger::test {
namespace {

/**
 * @brief Fixture for testing the correctness of parsing functions.
 */
class ParsingTest : public testing::Test {};

/**
 * @test Test the parsing of equality assertions.
 *
 * This includes equality assertions with statevectors and circuits.
 */
TEST_F(ParsingTest, EqualityAssertion) {
  // With statevector
  const auto a1 = parseAssertion("assert-eq 0.5, q[0]", "1, 0");
  ASSERT_EQ(a1->getType(), AssertionType::StatevectorEquality);
  ASSERT_EQ(a1->getTargetQubits().size(), 1);
  ASSERT_EQ(a1->getTargetQubits()[0], "q[0]");
  const auto* sv = dynamic_cast<StatevectorEqualityAssertion*>(a1.get());
  ASSERT_EQ(sv->getSimilarityThreshold(), 0.5);
  ASSERT_EQ(sv->getTargetStatevector().numQubits, 1);
  ASSERT_EQ(sv->getTargetStatevector().numStates, 2);
  ASSERT_EQ(sv->getTargetStatevector().amplitudes->real, 1);

  // With circuit
  const auto a2 = parseAssertion("assert-eq 0.5, q[0]", "qreg q[1]; h q[0];");
  ASSERT_EQ(a2->getType(), AssertionType::CircuitEquality);
  ASSERT_EQ(a2->getTargetQubits().size(), 1);
  ASSERT_EQ(a2->getTargetQubits()[0], "q[0]");
  const auto* c = dynamic_cast<CircuitEqualityAssertion*>(a2.get());
  ASSERT_EQ(c->getSimilarityThreshold(), 0.5);
  ASSERT_EQ(c->getCircuitCode(), "qreg q[1]; h q[0];");
}

/**
 * @test Test the parsing of entanglement assertions.
 */
TEST_F(ParsingTest, EntanglementAssertion) {
  const auto a = parseAssertion("assert-ent q[0], q[1]", "");
  ASSERT_EQ(a->getType(), AssertionType::Entanglement);
  ASSERT_EQ(a->getTargetQubits().size(), 2);
  ASSERT_EQ(a->getTargetQubits()[0], "q[0]");
  ASSERT_EQ(a->getTargetQubits()[1], "q[1]");
}

/**
 * @test Test the parsing of superposition assertions.
 */
TEST_F(ParsingTest, SuperpositionAssertion) {
  const auto a = parseAssertion("assert-sup q[0], q[1]", "");
  ASSERT_EQ(a->getType(), AssertionType::Superposition);
  ASSERT_EQ(a->getTargetQubits().size(), 2);
  ASSERT_EQ(a->getTargetQubits()[0], "q[0]");
  ASSERT_EQ(a->getTargetQubits()[1], "q[1]");
}

/**
 * @test Test parsing errors with statevector equality assertions.
 *
 * This includes similarity values outside the range [0, 1] and invalid
 * statevector sizes.
 */
TEST_F(ParsingTest, ErrorStatevectorEqualityAssertion) {
  ASSERT_THROW(parseAssertion("assert-eq 1.5, q[0]", "1, 0")->validate(),
               ParsingError);
  ASSERT_THROW(parseAssertion("assert-eq 0.5, q[0]", "1, 0, 0")->validate(),
               ParsingError);
  ASSERT_THROW(parseAssertion("assert-eq 0.5, q[0]", "1, 0, 0, 0")->validate(),
               ParsingError);
}

/**
 * @test Test parsing errors with circuit equality assertions.
 *
 * This includes similarity values outside the range [0, 1].
 */
TEST_F(ParsingTest, ErrorCircuitEqualityAssertion) {
  ASSERT_THROW(
      parseAssertion("assert-eq 1.5, q[0]", "qreg q[1]; h q[0];")->validate(),
      ParsingError);
}

/**
 * @test Test parsing errors when unsupported assertion types are used.
 */
TEST_F(ParsingTest, ErrorInvalidAssertion) {
  ASSERT_THROW(parseAssertion("assert-fake q[0]", ""), ParsingError);
}

/**
 * @test Test the parsing of complex numbers.
 *
 * This includes complex numbers that use `i` or `j` as the imaginary unit,
 * complex numbers only consisting of the real part, and complex numbers only
 * consisting of the imaginary part.
 */
TEST_F(ParsingTest, ComplexNumberParsing) {
  // With statevector
  const auto a1 = parseAssertion("assert-eq 0.5, q[0], q[1]",
                                 "0.5j, 0.5i, 0.5 + 0i, 0 - 0.5j");
  ASSERT_EQ(a1->getType(), AssertionType::StatevectorEquality);
  ASSERT_EQ(a1->getTargetQubits().size(), 2);
  const auto* sv = dynamic_cast<StatevectorEqualityAssertion*>(a1.get());
  const Span<Complex> amplitudes(sv->getTargetStatevector().amplitudes,
                                 sv->getTargetStatevector().numStates);
  for (size_t i = 0; i < 4; i++) {
    ASSERT_EQ(amplitudes[i].real, i != 2 ? 0.0 : 0.5);
    ASSERT_EQ(amplitudes[i].imaginary, i != 2 ? (i != 3 ? 0.5 : -0.5) : 0.0)
        << i;
  }
}

/**
 * @test Test parsing errors related to number parsing.
 *
 * This includes numbers outside the [0, 1] range for similarity thresholds and
 * complex numbers that are larger than the maximum double value.
 */
TEST_F(ParsingTest, ComplexNumberParsingErrorBadSimilarity) {
  // Similarity > 1
  ASSERT_THROW(parseAssertion("assert-eq 2, q[0]", "1, 0")->validate(),
               ParsingError);

  // Similarity out of double range
  ASSERT_THROW(parseAssertion("assert-eq 1e500, q[0]", "1, 0")->validate(),
               ParsingError);
}

/**
 * @test Test parsing errors related to invalid gate definitions.
 *
 * In this test, the gate `my_gate` is defined without a real body block.
 */
TEST_F(ParsingTest, BadGateDefinition) {
  const std::string input = "gate my_gate q0;";
  std::string output;
  ASSERT_THROW(preprocessCode(input, output), ParsingError);
}

/**
 * @test Test the error handling of bad function calls.
 *
 * In this test, the gate `my_gate` is called with the wrong number of
 * arguments.
 */
TEST_F(ParsingTest, BadFunctionCall) {
  const std::string input =
      "gate my_gate q0, q1 { h q0; h q1 } qreg q[3]; my_gate q[0];";
  std::string output;
  ASSERT_THROW(preprocessCode(input, output), ParsingError);
  const std::string input2 =
      "gate my_gate q0, q1 { h q0; h q1 } qreg q[3]; my_gate q[0], q[1], q[2];";
  ASSERT_THROW(preprocessCode(input2, output), ParsingError);
}

/**
 * @brief Check one valid classic condition expression.
 * @param input The expression to parse.
 * @param registerName The expected register name.
 * @param bitIndex The expected bit index, if any.
 * @param expectedValue The expected comparison value.
 * @param kind The expected comparison kind.
 */
void expectClassicCondition(const std::string& input,
                            const std::string& registerName,
                            const std::optional<size_t> bitIndex,
                            const size_t expectedValue,
                            const qc::ComparisonKind kind) {
  const auto condition = parseClassicConditionExpression(input);
  ASSERT_TRUE(condition.has_value()) << input;
  EXPECT_EQ(condition->registerName, registerName) << input;
  EXPECT_EQ(condition->bitIndex, bitIndex) << input;
  EXPECT_EQ(condition->expectedValue, expectedValue) << input;
  EXPECT_EQ(condition->kind, kind) << input;
}

/**
 * @test Test each comparator in a classic condition expression.
 */
TEST_F(ParsingTest, ClassicConditionComparators) {
  const std::vector<std::pair<std::string, qc::ComparisonKind>> cases{
      {"c == 1", qc::Eq},  {"c != 1", qc::Neq}, {"c < 1", qc::Lt},
      {"c <= 1", qc::Leq}, {"c > 1", qc::Gt},   {"c >= 1", qc::Geq},
  };
  for (const auto& [input, kind] : cases) {
    expectClassicCondition(input, "c", std::nullopt, 1, kind);
  }
}

/**
 * @test Test indexed, bare, parenthesized, and spaced classic conditions.
 *
 * A bare register or bit means an implicit comparison against zero with
 * `!=`. The leading parenthesis form matches the text passed by
 * `parseClassicConditionFromCode`.
 */
TEST_F(ParsingTest, ClassicConditionForms) {
  expectClassicCondition("c[0] == 1", "c", 0, 1, qc::Eq);
  expectClassicCondition("c", "c", std::nullopt, 0, qc::Neq);
  expectClassicCondition("c[0]", "c", 0, 0, qc::Neq);
  expectClassicCondition("(c == 1", "c", std::nullopt, 1, qc::Eq);
  expectClassicCondition("(c", "c", std::nullopt, 0, qc::Neq);
  expectClassicCondition("  c [ 0 ]  ==  1  ", "c", 0, 1, qc::Eq);
}

/**
 * @test Test malformed classic condition expressions.
 */
TEST_F(ParsingTest, ClassicConditionInvalid) {
  const std::vector<std::string> cases{
      "",
      "   ",
      "== 1",
      "c ==",
      "c == x",
      "c == 1x",
      "c[ == 1",
      "c[0]] == 1",
      "c[] == 1",
      "c[x] == 1",
      "c[0]x == 1",
      "c == 999999999999999999999999999999999999999",
      "c[999999999999999999999999999999999999999] == 1",
  };
  for (const auto& input : cases) {
    EXPECT_FALSE(parseClassicConditionExpression(input).has_value()) << input;
  }
}

/**
 * @test Document register names that the parser still accepts.
 *
 * Issue #468 tracks stricter register reference validation. Flip these
 * cases to expect `std::nullopt` when that validation lands.
 */
TEST_F(ParsingTest, ClassicConditionPermissiveRegisterNames) {
  expectClassicCondition("c2] == 1", "c2]", std::nullopt, 1, qc::Eq);
  expectClassicCondition("@# == 1", "@#", std::nullopt, 1, qc::Eq);
}

} // namespace
} // namespace mqt::debugger::test
