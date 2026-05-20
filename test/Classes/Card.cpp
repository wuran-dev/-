#include "Card.h"

USING_NS_CC;

Card* Card::create(CardFace face, CardSuit suit) {
    Card* card = new (std::nothrow) Card();
    if (card && card->init(face, suit)) {
        card->autorelease();
        return card;
    }
    CC_SAFE_DELETE(card);
    return nullptr;
}

bool Card::init(CardFace face, CardSuit suit) {
    if (!Node::init()) return false;

    _face = face;
    _suit = suit;
    const float cardW = 182.0f;
    const float cardH = 282.0f;

    setContentSize(Size(cardW, cardH));
    setAnchorPoint(Vec2(0.5f, 0.5f));

    _bgSprite = Sprite::create("res/card_general.png");
    if (!_bgSprite) return false;
    _bgSprite->setAnchorPoint(Vec2(0, 0));
    _bgSprite->setPosition(Vec2(0, 0));
    this->addChild(_bgSprite, 0);

    const bool red = isRedSuit();
    const char* color = red ? "red" : "black";
    const char* suitName = nullptr;
    switch (_suit) {
        case CardSuit::CLUBS:    suitName = "club";    break;
        case CardSuit::DIAMONDS: suitName = "diamond"; break;
        case CardSuit::HEARTS:   suitName = "heart";   break;
        case CardSuit::SPADES:   suitName = "spade";   break;
        default: return false;
    }

    char path[128];

    // Top-left: big number
    snprintf(path, sizeof(path), "res/number/big_%s_%s.png", color, getFaceFileName().c_str());
    auto bigNum = Sprite::create(path);
    if (bigNum) {
        bigNum->setAnchorPoint(Vec2(0, 1));
        bigNum->setPosition(Vec2(12, cardH - 12));
        bigNum->setScale(0.38f);
        this->addChild(bigNum, 1);
    }

    // Top-left: small suit
    snprintf(path, sizeof(path), "res/suits/%s.png", suitName);
    auto suitTL = Sprite::create(path);
    if (suitTL) {
        suitTL->setAnchorPoint(Vec2(0, 1));
        suitTL->setPosition(Vec2(62, cardH - 38));
        suitTL->setScale(0.55f);
        this->addChild(suitTL, 1);
    }

    // Bottom-right: small number (rotated 180)
    snprintf(path, sizeof(path), "res/number/small_%s_%s.png", color, getFaceFileName().c_str());
    auto smallNum = Sprite::create(path);
    if (smallNum) {
        smallNum->setAnchorPoint(Vec2(1, 0));
        smallNum->setPosition(Vec2(cardW - 10, 10));
        smallNum->setRotation(180.0f);
        this->addChild(smallNum, 1);
    }

    // Bottom-right: small suit (rotated 180)
    snprintf(path, sizeof(path), "res/suits/%s.png", suitName);
    auto suitBR = Sprite::create(path);
    if (suitBR) {
        suitBR->setAnchorPoint(Vec2(1, 0));
        suitBR->setPosition(Vec2(cardW - 42, 22));
        suitBR->setRotation(180.0f);
        suitBR->setScale(0.55f);
        this->addChild(suitBR, 1);
    }

    // Center: large suit
    snprintf(path, sizeof(path), "res/suits/%s.png", suitName);
    auto suitCenter = Sprite::create(path);
    if (suitCenter) {
        suitCenter->setAnchorPoint(Vec2(0.5f, 0.5f));
        suitCenter->setPosition(Vec2(cardW / 2, cardH / 2));
        suitCenter->setScale(1.2f);
        this->addChild(suitCenter, 1);
    }

    return true;
}

std::string Card::getFaceFileName() const {
    switch (_face) {
        case CardFace::ACE:   return "A";
        case CardFace::TWO:   return "2";
        case CardFace::THREE: return "3";
        case CardFace::FOUR:  return "4";
        case CardFace::FIVE:  return "5";
        case CardFace::SIX:   return "6";
        case CardFace::SEVEN: return "7";
        case CardFace::EIGHT: return "8";
        case CardFace::NINE:  return "9";
        case CardFace::TEN:   return "10";
        case CardFace::JACK:  return "J";
        case CardFace::QUEEN: return "Q";
        case CardFace::KING:  return "K";
        default: return "A";
    }
}

bool Card::isRedSuit() const {
    return _suit == CardSuit::DIAMONDS || _suit == CardSuit::HEARTS;
}

void Card::showHighlight(bool show) {
    if (!_bgSprite) return;
    if (show) {
        _bgSprite->setColor(Color3B(200, 200, 255));
    } else {
        _bgSprite->setColor(Color3B::WHITE);
    }
}

void Card::setFaceUp(bool up) {
    for (auto child : getChildren()) {
        if (child->getLocalZOrder() > 0) {
            child->setVisible(up);
        }
    }
}
