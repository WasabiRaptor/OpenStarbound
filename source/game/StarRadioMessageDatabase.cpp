#include "StarRadioMessageDatabase.hpp"
#include "StarRoot.hpp"
#include "StarAssets.hpp"

namespace Star {

EnumMap<RadioMessageType> const RadioMessageTypeNames{
    {RadioMessageType::Generic, "generic"},
    {RadioMessageType::Mission, "mission"},
    {RadioMessageType::Quest, "quest"},
    {RadioMessageType::Tutorial, "tutorial"},
};

RadioMessageDatabase::RadioMessageDatabase() {
  auto assets = Root::singleton().assets();
  auto& files = assets->scanExtension("radiomessages");
  for (auto& file : files) {
    try {
      Json messages = assets->json(file);
      for (auto pair : messages.iterateObject()) {
        if (m_radioMessages.contains(pair.first))
          throw RadioMessageDatabaseException(strf("Duplicate radiomessage {} in file {}", pair.first, file));

        m_radioMessages[pair.first] = pair.second.set("messageId", pair.first);
      }
    } catch (std::exception const& e) {
      throw RadioMessageDatabaseException(strf("Error loading radiomessages file {}", file), e);
    }
  }
}

RadioMessage RadioMessageDatabase::radioMessage(String const& messageName) const {
  if (auto message = m_radioMessages.maybe(messageName))
    return createRadioMessage(jsonMerge(Root::singleton().assets()->json("/radiomessages.config:messageDefaults"), message.value()));
  throw RadioMessageDatabaseException(strf("Unknown radio message {}", messageName));
}

Json RadioMessageDatabase::radioMessageConfig(String const& messageName) const {
  if (auto message = m_radioMessages.maybe(messageName))
    return jsonMerge(Root::singleton().assets()->json("/radiomessages.config:messageDefaults"), message.value());
  throw RadioMessageDatabaseException(strf("Unknown radio message {}", messageName));
}

RadioMessage RadioMessageDatabase::createRadioMessage(Json const& config) const {

  RadioMessage message;
  message.messageId = config.getString("messageId", "");
  if (message.messageId.empty())
    throw RadioMessageDatabaseException("Custom radio messages must specify a messageId!");
  message.type = RadioMessageTypeNames.getLeft(config.getString("type"));
  // mission messages default to non unique because they are already restricted to play
  // once per session (cleared on player init) but should repeat when the mission is replayed
  if (message.type == RadioMessageType::Mission)
    message.unique = config.getBool("unique", false);
  else
    message.unique = config.getBool("unique");
  message.important = config.getBool("important");
  message.text = config.getString("text");
  message.senderName = config.getString("senderName");
  message.portraitImage = config.getString("portraitImage");
  message.portraitFrames = config.getInt("portraitFrames");
  message.portraitSpeed = config.getFloat("portraitSpeed");
  message.textSpeed = config.getFloat("textSpeed");
  message.persistTime = config.getFloat("persistTime");
  message.chatterSound = config.getString("chatterSound");

  if (message.portraitFrames <= 0)
    throw RadioMessageDatabaseException(
        strf("Invalid portraitFrames {} in radio message config!", message.portraitFrames));

  return message;
}

}
