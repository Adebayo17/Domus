#ifndef FIELDEDITOR_H
#define FIELDEDITOR_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

// Max number of fields in a sequence
static constexpr uint8_t FIELDEDITOR_MAX_FIELDS = 8;
// Max digits per field
static constexpr uint8_t FIELDEDITOR_MAX_DIGITS = 4;

// A single editable field
struct Field {
    const char* label;      // displayed above input e.g. "Heure (HH)"
    uint8_t     digits;     // how many digits to collect (1-4)
    uint16_t    minVal;     // inclusive minimum
    uint16_t    maxVal;     // inclusive maximum
};

// Result of a feed() call
enum class FieldEditorResult : uint8_t 
{
    EDITING,    // still collecting input
    CONFIRMED,  // all fields complete — call getValue(i) to read
    CANCELLED   // user pressed * at any point
};

class FieldEditor 
{
    private:
        const Field*      _fields;
        uint8_t           _count;
        uint8_t           _fieldIdx;
        uint8_t           _digitIdx;
        char              _digitBuf[FIELDEDITOR_MAX_DIGITS + 1];
        uint16_t          _values[FIELDEDITOR_MAX_FIELDS];
        FieldEditorResult _result;

        void _commitField();
        void _nextField();
        
    public:
        FieldEditor();

        // Load a sequence of fields — resets state
        void load(const Field* fields, uint8_t count);

        // Feed one keypad character — returns current result
        FieldEditorResult feed(char c);

        // Get confirmed value for field index i
        uint16_t getValue(uint8_t i) const;

        // Current field index being edited
        uint8_t currentField() const;

        // Current digits entered so far in the active field
        uint8_t currentDigitCount() const;

        // Current partially-entered value (for display)
        uint16_t currentPartialValue() const;

        FieldEditorResult result() const;

        // Reset to first field
        void reset();
};

#endif // FIELDEDITOR_H