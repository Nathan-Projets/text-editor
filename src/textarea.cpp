#include "../includes/textarea.hpp"

// TODO: implement copy/paste
// TODO: implement overflow x-y, scrolling with mouse or shortcut ctrl + arrow up/down
// TODO: fix a bug where ctrl + <letter> is not getting codepoint

void TextArea::update(const Keyboard &keyboard)
{
    if (_isFocused)
    {
        _cursor.update(keyboard);

        const std::vector<Event> &events = keyboard.getEvents();
        for (size_t eventIt = 0; eventIt < events.size(); eventIt++)
        {
            const Event &event = events[eventIt];

            // handling text input
            if (keyboard.isPressed((KeyboardKey)event.key) && (event.key >= 32) && (event.key <= 125) && event.codepoint > 0)
            {
                _preferredColumn = -1;
                _data.insert(_cursor.at(), 1, event.codepoint);
                _cursor.move(CursorDirection::RIGHT);
                _dirty = true;
            }

            // handling special input
            if (event.key == KEY_BACKSPACE && keyboard.isPressed((KeyboardKey)event.key) && !_data.empty())
            {
                _preferredColumn = -1;
                if (_cursor.isSelecting())
                {
                    // delete whole selection
                    removeSelection();
                }
                else if (keyboard.isComboPressed({KEY_LEFT_CONTROL, KEY_BACKSPACE}))
                {
                    // delete per word
                    deleteByWord(CursorDirection::LEFT);
                }
                else if (_cursor.at() > 0)
                {
                    // delete per character
                    _cursor.move(CursorDirection::LEFT);
                    _cursor.moveAt(std::max(0, _cursor.at()));
                    _data.erase(_cursor.at(), 1);
                    _dirty = true;
                }
            }
            else if (event.key == KEY_DELETE && keyboard.isPressed((KeyboardKey)event.key) && !_data.empty())
            {
                _preferredColumn = -1;
                if (_cursor.isSelecting())
                {
                    // delete whole selection
                    removeSelection();
                }
                else if (keyboard.isComboPressed({KEY_LEFT_CONTROL, KEY_DELETE}))
                {
                    deleteByWord(CursorDirection::RIGHT);
                }
                else if (_cursor.at() < _data.size())
                {
                    // delete per character
                    _data.erase(_cursor.at(), 1);
                    _dirty = true;
                }
            }
            else if (event.key == KEY_ENTER && keyboard.isPressed((KeyboardKey)event.key))
            {
                _preferredColumn = -1;
                _data.insert(_cursor.at(), 1, '\n');
                _cursor.move(CursorDirection::RIGHT);
                _dirty = true;
            }
            else if (event.key == KEY_RIGHT && keyboard.isPressed((KeyboardKey)event.key) && !_data.empty())
            {
                _preferredColumn = -1;
                if (keyboard.isComboPressed({KEY_LEFT_CONTROL, KEY_LEFT_SHIFT, KEY_RIGHT}))
                {
                    if (!_cursor.isSelecting())
                    {
                        _cursor.startSelect();
                    }
                    moveByWord(CursorDirection::RIGHT);
                }
                else if (keyboard.isComboPressed({KEY_LEFT_SHIFT, KEY_RIGHT}))
                {
                    if (!_cursor.isSelecting())
                    {
                        _cursor.startSelect();
                    }
                    _cursor.at() = std::min((int)_data.size(), _cursor.at() + 1);
                }
                else if (keyboard.isComboPressed({KEY_LEFT_CONTROL, KEY_RIGHT}))
                {
                    if (_cursor.isSelecting())
                    {
                        _cursor.stopSelect();
                    }
                    moveByWord(CursorDirection::RIGHT);
                }
                else if (_cursor.isSelecting())
                {
                    _cursor.stopSelect();

                    if (_cursor.at() < _cursor.atSelect())
                    {
                        _cursor.moveAt(_cursor.atSelect());
                    }
                }
                else
                {
                    _cursor.at() = std::min((int)_data.size(), _cursor.at() + 1);
                }

                _dirty = true;
            }
            else if (event.key == KEY_LEFT && keyboard.isPressed((KeyboardKey)event.key) && !_data.empty())
            {
                _preferredColumn = -1;
                if (keyboard.isComboPressed({KEY_LEFT_CONTROL, KEY_LEFT_SHIFT, KEY_LEFT}))
                {
                    if (!_cursor.isSelecting())
                    {
                        _cursor.startSelect();
                    }
                    moveByWord(CursorDirection::LEFT);
                }
                else if (keyboard.isComboPressed({KEY_LEFT_SHIFT, KEY_LEFT}))
                {
                    if (!_cursor.isSelecting())
                    {
                        _cursor.startSelect();
                    }
                    _cursor.at() = std::max(0, _cursor.at() - 1);
                }
                else if (keyboard.isComboPressed({KEY_LEFT_CONTROL, KEY_LEFT}))
                {
                    if (_cursor.isSelecting())
                    {
                        _cursor.stopSelect();
                    }
                    moveByWord(CursorDirection::LEFT);
                }
                else if (_cursor.isSelecting())
                {
                    _cursor.stopSelect();

                    if (_cursor.at() > _cursor.atSelect())
                    {
                        _cursor.moveAt(_cursor.atSelect());
                    }
                }
                else
                {
                    _cursor.at() = std::max(0, _cursor.at() - 1);
                }

                _dirty = true;
            }
            else if ((event.key == KEY_UP || event.key == KEY_DOWN) && keyboard.isPressed((KeyboardKey)event.key))
            {
                const bool movingUp = event.key == KEY_UP;
                const KeyboardKey arrowKey = static_cast<KeyboardKey>(event.key);

                if (keyboard.isComboPressed({KEY_LEFT_CONTROL, arrowKey}))
                {
                    // TODO: scroll the textarea view
                }
                else
                {
                    const bool extendingSelection = keyboard.isComboPressed({KEY_LEFT_SHIFT, arrowKey});
                    if (_cursor.isSelecting() && !extendingSelection)
                    {
                        const int collapsePosition = movingUp
                                                         ? std::min(_cursor.at(), _cursor.atSelect())
                                                         : std::max(_cursor.at(), _cursor.atSelect());
                        _cursor.moveAt(collapsePosition);
                        _cursor.stopSelect();
                        _preferredColumn = -1;
                    }
                    else
                    {
                        if (extendingSelection && !_cursor.isSelecting())
                        {
                            _cursor.startSelect();
                        }
                        moveVertical(movingUp);
                    }
                }

                _dirty = true;
            }
        }
    }

    if (_dirty)
    {
        _cursor.update(keyboard, _data, position);
        _dirty = false;
    }
}

void TextArea::render()
{
    _cursor.render();

    // TODO: make configurable font color
    DrawText(_data.c_str(), position.x, position.y, _fontsize, LIGHT_GRAY);
}

void TextArea::setIsFocused(bool isFocused)
{
    _isFocused = isFocused;
}

void TextArea::removeSelection()
{
    // delete selection
    if (_cursor.at() > _cursor.atSelect())
    {
        _data.erase(_cursor.atSelect(), _cursor.at() - _cursor.atSelect());
        _cursor.moveAt(std::max(0, _cursor.atSelect()));
    }
    else if (_cursor.at() < _cursor.atSelect())
    {
        _data.erase(_cursor.at(), _cursor.atSelect() - _cursor.at());
        _cursor.moveAt(std::max(0, _cursor.at()));
    }
    else
    {
        // no selection, so delete per character
        _cursor.move(CursorDirection::LEFT);
        _cursor.moveAt(std::max(0, _cursor.at()));
        _data.erase(_cursor.at(), 1);
    }

    _cursor.stopSelect();
    _dirty = true;
}

void TextArea::deleteByWord(CursorDirection direction)
{
    int current = _cursor.at();
    int boundary = wordBoundary(direction);
    int start = std::min(current, boundary);
    int length = std::max(current, boundary) - start;

    if (length == 0)
    {
        return;
    }

    _data.erase(start, length);
    _cursor.moveAt(start);
    _dirty = true;
}

void TextArea::moveByWord(CursorDirection direction)
{
    _cursor.moveAt(wordBoundary(direction));
}

void TextArea::moveVertical(bool moveUp)
{
    const int cursor = _cursor.at();
    const int currentLineStart = lineStartAt(cursor);
    const int currentLineEnd = lineEndAt(currentLineStart);

    int targetLineStart;
    int targetLineEnd;

    if (moveUp)
    {
        if (currentLineStart == 0)
        {
            return;
        }

        targetLineEnd = currentLineStart - 1;
        targetLineStart = lineStartAt(targetLineEnd);
    }
    else
    {
        if (currentLineEnd == static_cast<int>(_data.size()))
        {
            return;
        }

        targetLineStart = currentLineEnd + 1;
        targetLineEnd = lineEndAt(targetLineStart);
    }

    // keep the original column even when a short line clamps the cursor.
    if (_preferredColumn < 0)
    {
        _preferredColumn = cursor - currentLineStart;
    }

    const int targetColumn = std::min(_preferredColumn, targetLineEnd - targetLineStart);
    _cursor.moveAt(targetLineStart + targetColumn);
}

int TextArea::lineStartAt(int position) const
{
    if (position == 0)
    {
        return 0;
    }

    const size_t lineBreak = _data.rfind('\n', position - 1);
    return lineBreak == std::string::npos ? 0 : static_cast<int>(lineBreak + 1);
}

int TextArea::lineEndAt(int lineStart) const
{
    const size_t lineBreak = _data.find('\n', lineStart);
    return lineBreak == std::string::npos ? static_cast<int>(_data.size()) : static_cast<int>(lineBreak);
}

int TextArea::wordBoundary(CursorDirection direction)
{
    if (direction == CursorDirection::NONE)
    {
        return _cursor.at();
    }

    int offset = static_cast<int>(direction);
    int cursor = _cursor.at();

    if (direction == CursorDirection::LEFT)
    {
        --cursor;
    }

    if (cursor < 0 || cursor >= static_cast<int>(_data.size()))
    {
        return direction == CursorDirection::LEFT ? 0 : static_cast<int>(_data.size());
    }

    unsigned char character = static_cast<unsigned char>(_data[cursor]);
    if (std::isalnum(character))
    {
        cursor += offset;

        if (cursor >= 0 && cursor < static_cast<int>(_data.size()))
        {
            cursor = moveWhile(cursor, offset, [](unsigned char ch)
                               { return std::isalnum(ch); });
        }
    }
    else if (std::ispunct(character))
    {
        cursor += offset;

        if (cursor >= 0 && cursor < static_cast<int>(_data.size()))
        {
            unsigned char nextCharacter = static_cast<unsigned char>(_data[cursor]);
            if (std::isalnum(nextCharacter))
            {
                cursor = moveWhile(cursor, offset, [](unsigned char ch)
                                   { return std::isalnum(ch); });
            }
            else
            {
                cursor = moveWhile(cursor, offset, [](unsigned char ch)
                                   { return std::ispunct(ch); });
            }
        }
    }
    else if (std::isspace(character))
    {
        cursor += offset;

        if (cursor >= 0 && cursor < static_cast<int>(_data.size()))
        {
            cursor = moveWhile(cursor, offset, [](unsigned char ch)
                               { return std::isspace(ch); });

            if (cursor >= 0 && cursor < static_cast<int>(_data.size()))
            {
                unsigned char nextCharacter = static_cast<unsigned char>(_data[cursor]);

                if (std::isalnum(nextCharacter))
                {
                    cursor = moveWhile(cursor, offset, [](unsigned char ch)
                                       { return std::isalnum(ch); });
                }
                else
                {
                    cursor = moveWhile(cursor, offset, [](unsigned char ch)
                                       { return std::ispunct(ch); });
                }
            }
        }
    }
    else
    {
        cursor += offset;
    }

    if (direction == CursorDirection::LEFT)
    {
        ++cursor;
    }
    return std::min(std::max(0, cursor), static_cast<int>(_data.size()));
}

int TextArea::moveWhile(int cursor, int offset, auto predicate)
{
    while (predicate(static_cast<unsigned char>(_data[cursor])))
    {
        cursor += offset;
        if (cursor < 0 || cursor >= static_cast<int>(_data.size()))
        {
            break;
        }
    }
    return cursor;
}
