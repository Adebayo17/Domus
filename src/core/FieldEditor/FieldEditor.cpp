#include "FieldEditor.h"
#include <string.h>
#include <stdlib.h>

FieldEditor::FieldEditor()
    : _fields(nullptr)
    , _count(0)
    , _fieldIdx(0)
    , _digitIdx(0)
    , _result(FieldEditorResult::EDITING)
{
    memset(_digitBuf, 0, sizeof(_digitBuf));
    memset(_values,   0, sizeof(_values));
}

void FieldEditor::load(const Field* fields, uint8_t count) {
    _fields   = fields;
    _count    = (count > FIELDEDITOR_MAX_FIELDS) ? FIELDEDITOR_MAX_FIELDS : count;
    reset();
}

void FieldEditor::reset() {
    _fieldIdx = 0;
    _digitIdx = 0;
    _result   = FieldEditorResult::EDITING;
    memset(_digitBuf, 0, sizeof(_digitBuf));
    memset(_values,   0, sizeof(_values));
}

FieldEditorResult FieldEditor::feed(char c) {
    if (_result != FieldEditorResult::EDITING) return _result;
    if (!_fields || _count == 0) return _result;

    // Cancel
    if (c == '*') {
        _result = FieldEditorResult::CANCELLED;
        return _result;
    }

    const Field& f = _fields[_fieldIdx];

    // Backspace: # before field is full clears last digit
    if (c == '#') {
        if (_digitIdx == 0) return _result; // nothing to delete
        _digitBuf[--_digitIdx] = '\0';
        return _result;
    }

    // Only accept digits
    if (c < '0' || c > '9') return _result;

    // Accumulate digit
    if (_digitIdx < f.digits && _digitIdx < FIELDEDITOR_MAX_DIGITS) {
        _digitBuf[_digitIdx++] = c;
        _digitBuf[_digitIdx]   = '\0';
    }

    // Auto-confirm when expected digit count reached
    if (_digitIdx == f.digits) {
        _commitField();
    }

    return _result;
}

void FieldEditor::_commitField() {
    if (!_fields) return;
    const Field& f = _fields[_fieldIdx];

    uint16_t val = static_cast<uint16_t>(atoi(_digitBuf));

    // Clamp to valid range
    if (val < f.minVal) val = f.minVal;
    if (val > f.maxVal) val = f.maxVal;

    _values[_fieldIdx] = val;
    _nextField();
}

void FieldEditor::_nextField() {
    _fieldIdx++;
    _digitIdx = 0;
    memset(_digitBuf, 0, sizeof(_digitBuf));

    if (_fieldIdx >= _count) {
        _result = FieldEditorResult::CONFIRMED;
    }
}

uint16_t FieldEditor::getValue(uint8_t i) const {
    if (i >= FIELDEDITOR_MAX_FIELDS) return 0;
    return _values[i];
}

uint8_t           FieldEditor::currentField()        const { return _fieldIdx; }
uint8_t           FieldEditor::currentDigitCount()   const { return _digitIdx; }
FieldEditorResult FieldEditor::result()              const { return _result; }

uint16_t FieldEditor::currentPartialValue() const {
    if (_digitIdx == 0) return 0;
    return static_cast<uint16_t>(atoi(_digitBuf));
}