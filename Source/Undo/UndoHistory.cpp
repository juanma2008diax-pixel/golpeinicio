#include "UndoHistory.h"

namespace pulsearc
{

UndoHistory::UndoHistory(size_t maxEntries)
    : maxEntries_(maxEntries < 4 ? 4 : maxEntries)
{
    history_.emplace_back();
}

void UndoHistory::reset(const CurveUndoSnapshot& initialState)
{
    history_.clear();
    history_.push_back(initialState);
    cursor_ = 0;
}

void UndoHistory::push(const CurveUndoSnapshot& state)
{
    if (!history_.empty() && history_[cursor_] == state)
        return;

    // Discard any redo branch above cursor
    if (cursor_ + 1 < history_.size())
        history_.erase(history_.begin() + static_cast<std::ptrdiff_t>(cursor_ + 1), history_.end());

    history_.push_back(state);
    if (history_.size() > maxEntries_)
    {
        history_.erase(history_.begin());
    }
    cursor_ = history_.size() - 1;
}

const CurveUndoSnapshot* UndoHistory::undo()
{
    if (!canUndo())
        return nullptr;
    --cursor_;
    return &history_[cursor_];
}

const CurveUndoSnapshot* UndoHistory::redo()
{
    if (!canRedo())
        return nullptr;
    ++cursor_;
    return &history_[cursor_];
}

const CurveUndoSnapshot& UndoHistory::current() const
{
    return history_[cursor_];
}

} // namespace pulsearc
