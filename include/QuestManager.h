// QuestManager.h
// Owns the four independent NPC quest states and their player-facing text.
#pragma once
#include <cstddef>
#include <string>
#include <vector>

enum class QuestState { NotStarted, Active, Completed };

struct QuestDefinition {
    int id = -1;
    std::string title;
    std::string npcName;
    std::string objective;
    std::string introduction;
    std::string activeText;
    std::string completionText;
};

class QuestManager {
public:
    QuestManager();

    void reset();
    bool activateQuest(int questId);
    bool completeQuest(int questId);

    const QuestDefinition& getDefinition(int questId) const;
    QuestState getState(int questId) const;
    std::size_t getQuestCount() const { return definitions_.size(); }
    int getCompletedCount() const;
    int getActiveCount() const;
    bool allCompleted() const;

private:
    std::vector<QuestDefinition> definitions_;
    std::vector<QuestState> states_;
};
