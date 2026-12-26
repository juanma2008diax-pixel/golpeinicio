#pragma once

#include "../DSP/CurveData.h"

#include <vector>

namespace pulsearc
{

struct CurveUndoSnapshot
{
    dsp::CurveData curveA;
    dsp::CurveData curveB;
    int stereoMode = 0;
    int divisionIdx = 3;

    bool operator==(const CurveUndoSnapshot& other) const noexcept
    {
        return curveA == other.curveA
            && curveB == other.curveB
            && stereoMode == other.stereoMode
            && divisionIdx == other.divisionIdx;
    }
    bool operator!=(const CurveUndoSnapshot& other) const noexcept { return !(*this == other); }
};

/** Bounded linear undo/redo history for curve edits and mode changes. */
class UndoHistory
{
public:
    explicit UndoHistory(size_t maxEntries = 80);

    void reset(const CurveUndoSnapshot& initialState);
    void push(const CurveUndoSnapshot& state);

    bool canUndo() const noexcept { return cursor_ > 0; }
    bool canRedo() const noexcept { return cursor_ + 1 < history_.size(); }

    const CurveUndoSnapshot* undo();
    const CurveUndoSnapshot* redo();
    const CurveUndoSnapshot& current() const;

    size_t size() const noexcept { return history_.size(); }

private:
    size_t maxEntries_;
    std::vector<CurveUndoSnapshot> history_;
    size_t cursor_ = 0;
};

} // namespace pulsearc
