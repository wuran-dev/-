#pragma once
#include "cocos2d.h"

enum class CardSuit {
    CLUBS = 0,
    DIAMONDS,
    HEARTS,
    SPADES,
    COUNT
};

enum class CardFace {
    ACE = 0,
    TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE, TEN,
    JACK, QUEEN, KING,
    COUNT
};

// Poker card node: assembles card_general.png with number and suit images.
// Extendable: override or add child nodes for new visual elements (highlight, mark, etc.)
class Card : public cocos2d::Node {
public:
    static Card* create(CardFace face, CardSuit suit);

    int getValue() const { return static_cast<int>(_face) + 1; }
    CardFace getFace() const { return _face; }
    CardSuit getSuit() const { return _suit; }

    void setOriginalPosition(const cocos2d::Vec2& pos) { _originalPos = pos; }
    cocos2d::Vec2 getOriginalPosition() const { return _originalPos; }

    void showHighlight(bool show);
    void setFaceUp(bool up);

private:
    virtual bool init(CardFace face, CardSuit suit);
    std::string getFaceFileName() const;
    bool isRedSuit() const;

    CardFace _face;
    CardSuit _suit;
    cocos2d::Vec2 _originalPos;
    cocos2d::Sprite* _bgSprite = nullptr;
};
