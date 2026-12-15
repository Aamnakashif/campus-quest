// QuestManager.cpp
#include "QuestManager.h"
#include <stdexcept>

QuestManager::QuestManager()
    : definitions_{
          {0,
           "Recover the missing DMM",
           "Ayesha — EE Department Student",
           "Find the Digital Multimeter (DMM)",
           "Hey! Can you help me? I have an electronics exam coming up, and I've misplaced my DMM somewhere around campus. I really need it before my practical!",
           "The DMM should be somewhere on campus. Keep looking.",
           "DMM recovered! Good luck with your practical."},
          {1,
           "Recover the university ID",
           "Hamza — Photo Chowk Student",
           "Find the missing university ID card",
           "Oh no! I can't find my university ID card. I think I dropped it while walking around campus. Could you help me find it?",
           "My ID card must be nearby. Please check the paths and lawns.",
           "ID card recovered! You saved me a trip to Student Services."},
          {2,
           "Find the project component",
           "Sara — Physics Project Student",
           "Find the missing electronic chip",
           "I'm working on a small electronics project, but I've misplaced one of the components I need. I think I had it somewhere around campus. Can you help me find it?",
           "The chip is small, so search carefully around the academic walkways.",
           "Project chip recovered! My prototype can finally work."},
          {3,
           "Recover the university document",
           "Bilal — Library Student",
           "Find the missing research scroll",
           "I had something important with me earlier, and now I can't find it anywhere. It's a research document, and I really need it back. Could you help me?",
           "The document may have been carried away from the Library plaza.",
           "Research scroll recovered! The Library thanks you."}},
      states_(definitions_.size(), QuestState::NotStarted) {}

void QuestManager::reset() {
    states_.assign(definitions_.size(), QuestState::NotStarted);
}

bool QuestManager::activateQuest(int questId) {
    if (questId < 0 || static_cast<std::size_t>(questId) >= states_.size()) {
        return false;
    }
    if (states_[static_cast<std::size_t>(questId)] != QuestState::NotStarted) {
        return false;
    }
    states_[static_cast<std::size_t>(questId)] = QuestState::Active;
    return true;
}

bool QuestManager::completeQuest(int questId) {
    if (questId < 0 || static_cast<std::size_t>(questId) >= states_.size()) {
        return false;
    }
    QuestState& state = states_[static_cast<std::size_t>(questId)];
    if (state != QuestState::Active) {
        return false;
    }
    state = QuestState::Completed;
    return true;
}

const QuestDefinition& QuestManager::getDefinition(int questId) const {
    if (questId < 0 || static_cast<std::size_t>(questId) >= definitions_.size()) {
        throw std::out_of_range("QuestManager: invalid quest id");
    }
    return definitions_[static_cast<std::size_t>(questId)];
}

QuestState QuestManager::getState(int questId) const {
    if (questId < 0 || static_cast<std::size_t>(questId) >= states_.size()) {
        return QuestState::NotStarted;
    }
    return states_[static_cast<std::size_t>(questId)];
}

int QuestManager::getCompletedCount() const {
    int count = 0;
    for (QuestState state : states_) {
        if (state == QuestState::Completed) ++count;
    }
    return count;
}

int QuestManager::getActiveCount() const {
    int count = 0;
    for (QuestState state : states_) {
        if (state == QuestState::Active) ++count;
    }
    return count;
}

bool QuestManager::allCompleted() const {
    return !states_.empty() && getCompletedCount() == static_cast<int>(states_.size());
}
