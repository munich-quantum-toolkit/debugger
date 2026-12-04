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
 * @file LineEditor.hpp
 * @brief A minimal line editor for the debugger CLI.
 */

#pragma once

#include <iosfwd>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mqt::debugger {

/**
 * @brief A minimal line editor that reads one line at a time from an
 * `std::istream` and echoes to an `std::ostream`.
 *
 * The editor is agnostic to whether the underlying streams are backed by a
 * real terminal (in raw mode) or by in-memory buffers used from tests.
 * It parses the common CSI escape sequences (`Left`, `Right`, `Ctrl+Left`,
 * `Ctrl+Right`, `Home`, `End`, `Delete`, `Up`, `Down`) and handles `Backspace`,
 * `Ctrl+U`, `Ctrl+D` (on an empty line, end of input), and `Ctrl+C` (end of
 * input).
 * Other CSI sequences, such as function keys, can be bound to commands with
 * `bindKey`.
 * An in-memory history is available via `Up`/`Down` after entries are added
 * with `addToHistory`.
 *
 * Terminal setup (raw mode / VT sequences) is the responsibility of the caller.
 * In production, pair this class with a `RawModeTerminal` scope.
 */
class LineEditor {
public:
  /**
   * @brief Construct the editor with input and output streams and a prompt.
   * @param input The source of user input (typically `std::cin`).
   * @param output The sink for echoed characters and redraws (typically
   * `std::cout`).
   * @param prompt The prompt to display before the input area.
   */
  LineEditor(std::istream& input, std::ostream& output,
             std::string_view prompt);

  ~LineEditor() = default;

  LineEditor(const LineEditor&) = delete;
  LineEditor& operator=(const LineEditor&) = delete;
  LineEditor(LineEditor&&) = delete;
  LineEditor& operator=(LineEditor&&) = delete;

  /**
   * @brief Read one line from the input stream, echoing the prompt first.
   * @return The line entered by the user, without a trailing newline, or
   * `std::nullopt` if end of input was reached before any newline, or if the
   * user pressed `Ctrl+C`, or `Ctrl+D` on an empty buffer. An engaged
   * optional holding an empty string means the user pressed Enter on an empty
   * buffer.
   */
  [[nodiscard]] std::optional<std::string> readLine();

  /**
   * @brief Add a line to the in-memory history, accessible via `Up`/`Down`.
   * @param line The line to remember.
   */
  void addToHistory(std::string_view line);

  /**
   * @brief Bind a CSI escape sequence to a command string.
   *
   * When the terminal delivers a CSI sequence whose parameter bytes and final
   * byte match the ones registered here, `readLine` replaces the current buffer
   * with @p command and returns immediately, as if the user had typed
   * @p command and pressed Enter.
   *
   * Typical use is binding function keys (`F5`, `F6`, ...) to debugger
   * commands.
   *
   * @param csiSequence Parameter bytes followed by the final byte of the CSI
   * sequence (for example `"15~"` for `F5`).
   * @param command The command string to auto-submit when the sequence is
   * received.
   */
  void bindKey(std::string_view csiSequence, std::string_view command);

  /**
   * @brief Whether the last `readLine` call returned because a registered
   * binding fired, rather than because the user typed a line and pressed
   * Enter.
   *
   * @return `true` if the last `readLine` finished via a binding, `false`
   * otherwise (typed line, EOF, or no call yet).
   */
  [[nodiscard]] bool wasBound() const noexcept;

private:
  struct ReadLineState;

  void redraw(const ReadLineState& state) const;

  void handleBackspace(ReadLineState& state) const;
  void handleClearLine(ReadLineState& state) const;
  void handleDelete(ReadLineState& state) const;
  void moveLeft(ReadLineState& state) const;
  void moveRight(ReadLineState& state) const;
  void moveHome(ReadLineState& state) const;
  void moveEnd(ReadLineState& state) const;
  void moveWordLeft(ReadLineState& state) const;
  void moveWordRight(ReadLineState& state) const;
  void insertChar(unsigned char c, ReadLineState& state) const;
  void recallOlder(ReadLineState& state) const;
  void recallNewer(ReadLineState& state) const;
  void handleEscape(ReadLineState& state) const;

  /// Source of user input. Must outlive this object.
  std::istream& input;

  /// Sink for prompt echoes and redraws. Must outlive this object.
  std::ostream& output;

  /// Text printed once at the start of every `readLine` call.
  std::string prompt;

  /// In-memory list of previously submitted lines.
  /// Oldest first, navigated by `Up`/`Down` inside a `readLine` call.
  std::vector<std::string> history;

  /// CSI-sequence-to-command bindings registered via `bindKey`.
  /// The key is the parameter bytes plus the final byte of the CSI sequence
  /// (e.g. `"15~"` for `F5`).
  /// The value is the command auto-submitted when that sequence fires.
  std::map<std::string, std::string> keyBindings;

  /// `true` if the last `readLine` returned because a bound key fired rather
  /// than because the user pressed Enter on a typed line.
  bool lastBound{false};

  /// `true` if the last `readLine` returned on a `\r`, so the next call must
  /// silently drop one leading `\n` to consume a CRLF pair as one Enter.
  bool lastWasCR{false};
};

} // namespace mqt::debugger
