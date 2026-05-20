#include "GameScene.h"
#include "json/document.h"

USING_NS_CC;

const float GameScene::kTableHeight = 1500.0f;
const float GameScene::kBottomHeight = 580.0f;
const float GameScene::kDesignW = 1080.0f;
const float GameScene::kDesignH = 2080.0f;

// Bottom area positions
static const Vec2 kDrawPilePos(300, 290);       // face-down draw pile center
static const Vec2 kFaceUpPos(780, 290);          // face-up card center
static const float kDrawOffsetY = 15.0f;         // offset between stacked draw cards

static UndoRecord* makeUndo(UndoRecord::Type t, Card* moved, Card* prev) {
    auto r = new (std::nothrow) UndoRecord();
    if (r) { r->type = t; r->movedCard = moved; r->prevFaceUp = prev; r->autorelease(); }
    return r;
}

Scene* GameScene::createScene() { return GameScene::create(); }

bool GameScene::init() {
    if (!Scene::init()) return false;

    _bottomLayer = Layer::create();
    _bottomLayer->setContentSize(Size(kDesignW, kBottomHeight));
    _bottomLayer->setPosition(Vec2(0, 0));
    this->addChild(_bottomLayer, 1);

    _tableLayer = Layer::create();
    _tableLayer->setContentSize(Size(kDesignW, kTableHeight));
    _tableLayer->setPosition(Vec2(0, kBottomHeight));
    this->addChild(_tableLayer, 0);

    if (!loadLevel("level_1.json")) {
        auto label = Label::createWithTTF("Failed to load level!", "fonts/arial.ttf", 36);
        label->setPosition(Vec2(kDesignW / 2, kDesignH / 2));
        this->addChild(label);
        return true;
    }

    buildTableCards();
    buildBottomUI();
    updateMoveLabel();
    refreshHighlights();

    auto listener = EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(false);
    listener->onTouchBegan = CC_CALLBACK_2(GameScene::onTouchBegan, this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);

    return true;
}

// --- Level loading ---
bool GameScene::loadLevel(const std::string& filePath) {
    std::string content = FileUtils::getInstance()->getStringFromFile(filePath);
    if (content.empty()) return false;

    rapidjson::Document doc;
    doc.Parse<0>(content.c_str());
    if (doc.HasParseError()) return false;

    // Table cards
    if (doc.HasMember("Playfield") && doc["Playfield"].IsArray()) {
        const auto& arr = doc["Playfield"];
        for (rapidjson::SizeType i = 0; i < arr.Size(); ++i) {
            const auto& obj = arr[i];
            auto face = static_cast<CardFace>(obj["CardFace"].GetInt());
            auto suit = static_cast<CardSuit>(obj["CardSuit"].GetInt());
            float x = obj["Position"]["x"].GetFloat();
            float y = obj["Position"]["y"].GetFloat();
            auto card = Card::create(face, suit);
            if (card) {
                card->setPosition(Vec2(x, y));
                card->setOriginalPosition(Vec2(x, y));
                card->setFaceUp(true);
                _tableCards.pushBack(card);
            }
        }
    }

    // Face-down draw pile
    if (doc.HasMember("DrawPile") && doc["DrawPile"].IsArray()) {
        const auto& arr = doc["DrawPile"];
        for (rapidjson::SizeType i = 0; i < arr.Size(); ++i) {
            const auto& obj = arr[i];
            auto face = static_cast<CardFace>(obj["CardFace"].GetInt());
            auto suit = static_cast<CardSuit>(obj["CardSuit"].GetInt());
            auto card = Card::create(face, suit);
            if (card) {
                card->setFaceUp(false); // face-down in draw pile
                _drawPile.pushBack(card);
            }
        }
    }

    // Initial face-up card
    if (doc.HasMember("FaceUp") && doc["FaceUp"].IsArray() && doc["FaceUp"].Size() > 0) {
        const auto& obj = doc["FaceUp"][0];
        auto face = static_cast<CardFace>(obj["CardFace"].GetInt());
        auto suit = static_cast<CardSuit>(obj["CardSuit"].GetInt());
        _faceUpCard = Card::create(face, suit);
        if (_faceUpCard) {
            _faceUpCard->setFaceUp(true);
        }
    }

    _maxMoves = doc.HasMember("MaxMoves") ? doc["MaxMoves"].GetInt()
                                          : (int)_tableCards.size() * 3;
    _movesUsed = 0;

    CCLOG("Level: %d table, %d draw, faceUp=%s, maxMoves=%d",
          (int)_tableCards.size(), (int)_drawPile.size(),
          _faceUpCard ? "yes" : "no", _maxMoves);
    return true;
}

// --- Table cards ---
void GameScene::buildTableCards() {
    for (auto card : _tableCards) {
        _tableLayer->addChild(card);
    }
}

// --- Bottom UI ---
void GameScene::buildBottomUI() {
    auto bg = LayerColor::create(Color4B(34, 100, 60, 255), kDesignW, kBottomHeight);
    bg->setPosition(Vec2(0, 0));
    _bottomLayer->addChild(bg, -1);

    // Draw pile label
    auto drawLabel = Label::createWithTTF("Draw Pile", "fonts/arial.ttf", 24);
    drawLabel->setPosition(Vec2(kDrawPilePos.x, kDrawPilePos.y + 170));
    _bottomLayer->addChild(drawLabel);

    // Draw pile cards (face-down, stacked)
    for (ssize_t i = 0; i < (ssize_t)_drawPile.size(); ++i) {
        auto card = _drawPile.at(i);
        card->setPosition(Vec2(kDrawPilePos.x, kDrawPilePos.y + i * kDrawOffsetY));
        _bottomLayer->addChild(card);
    }

    _drawCountLabel = Label::createWithTTF("", "fonts/arial.ttf", 20);
    _drawCountLabel->setPosition(Vec2(kDrawPilePos.x, kDrawPilePos.y - 160));
    _bottomLayer->addChild(_drawCountLabel);

    // Face-up area label
    auto fuLabel = Label::createWithTTF("Active Card", "fonts/arial.ttf", 24);
    fuLabel->setPosition(Vec2(kFaceUpPos.x, kFaceUpPos.y + 170));
    _bottomLayer->addChild(fuLabel);

    // Place initial face-up card
    if (_faceUpCard) {
        placeFaceUpCard(_faceUpCard);
    }

    _faceUpLabel = Label::createWithTTF("", "fonts/arial.ttf", 48);
    _faceUpLabel->setPosition(Vec2(kFaceUpPos.x, kFaceUpPos.y - 165));
    _bottomLayer->addChild(_faceUpLabel);

    _moveLabel = Label::createWithTTF("", "fonts/arial.ttf", 28);
    _moveLabel->setPosition(Vec2(kDesignW / 2, 35));
    _bottomLayer->addChild(_moveLabel);

    // Undo button
    auto undoLabel = Label::createWithTTF("Undo", "fonts/arial.ttf", 32);
    auto undoItem = MenuItemLabel::create(undoLabel, CC_CALLBACK_1(GameScene::onUndo, this));
    undoItem->setPosition(Vec2(kDesignW - 100, kBottomHeight - 40));
    auto menu = Menu::create(undoItem, nullptr);
    menu->setPosition(Vec2::ZERO);
    _bottomLayer->addChild(menu);
}

void GameScene::placeFaceUpCard(Card* card) {
    if (!card) return;
    card->retain();
    if (card->getParent()) {
        card->removeFromParent();
    }
    card->setFaceUp(true);
    card->setPosition(kFaceUpPos);
    _bottomLayer->addChild(card);
    card->release();

    if (_faceUpLabel) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", card->getValue());
        _faceUpLabel->setString(buf);
    }
}

void GameScene::updateMoveLabel() {
    char buf[64];
    snprintf(buf, sizeof(buf), "Moves: %d / %d", _movesUsed, _maxMoves);
    _moveLabel->setString(buf);

    char buf2[32];
    snprintf(buf2, sizeof(buf2), "%d left", (int)_drawPile.size());
    _drawCountLabel->setString(buf2);
}

// --- Touch ---
bool GameScene::onTouchBegan(Touch* touch, Event* event) {
    if (_gameOver) return false;

    Vec2 screenPos = touch->getLocation();

    // 1. Check draw pile (face-down stack)
    Vec2 bp = _bottomLayer->convertToNodeSpace(screenPos);
    if (!_drawPile.empty()) {
        // The draw pile is stacked; click the topmost visible card
        auto topDraw = _drawPile.back();
        Size sz = topDraw->getContentSize();
        Rect r(topDraw->getPositionX() - sz.width / 2,
               topDraw->getPositionY() - sz.height / 2,
               sz.width, sz.height);
        if (r.containsPoint(bp)) {
            flipFromDrawPile();
            return true;
        }
    }

    // 2. Check table cards
    Vec2 tp = _tableLayer->convertToNodeSpace(screenPos);
    for (auto card : _tableCards) {
        Size sz = card->getContentSize();
        Rect r(card->getPositionX() - sz.width / 2,
               card->getPositionY() - sz.height / 2,
               sz.width, sz.height);
        if (r.containsPoint(tp)) {
            tryMatchTableCard(card);
            return true;
        }
    }
    return false;
}

// --- Flip from draw pile to face-up ---
void GameScene::flipFromDrawPile() {
    if (_drawPile.empty()) return;

    auto card = _drawPile.back();

    // Record undo
    auto undo = makeUndo(UndoRecord::DRAW_FLIP, card, _faceUpCard);
    if (undo) {
        _undoRecords.pushBack(undo);
    }

    // Remove from draw pile
    card->retain();
    _drawPile.popBack();
    _bottomLayer->removeChild(card);

    // Animate to face-up position
    card->setFaceUp(true);
    auto move = MoveTo::create(0.2f, kFaceUpPos);
    auto cb = CallFunc::create([this, card]() {
        placeFaceUpCard(card); // ensure it's properly placed
        _faceUpCard = card;
        updateMoveLabel();
        refreshHighlights();
        checkGameEnd();
    });
    card->runAction(Sequence::create(move, cb, nullptr));
    card->release();

    _movesUsed++;
    updateMoveLabel();
}

// --- Try table card match ---
void GameScene::tryMatchTableCard(Card* card) {
    if (!_faceUpCard) return;

    int targetVal = _faceUpCard->getValue();
    int cardVal = card->getValue();
    bool match = (cardVal == targetVal - 1) || (cardVal == targetVal + 1);

    if (!match) {
        card->showHighlight(true);
        card->runAction(Sequence::create(
            DelayTime::create(0.1f),
            CallFunc::create([card]() { card->showHighlight(false); }),
            nullptr
        ));
        return;
    }

    // Record undo
    auto undo = makeUndo(UndoRecord::TABLE_MATCH, card, _faceUpCard);
    if (undo) {
        _undoRecords.pushBack(undo);
    }

    _movesUsed++;
    updateMoveLabel();

    // Remove from table
    Vec2 worldPos = _tableLayer->convertToWorldSpace(card->getPosition());
    card->retain();
    _tableLayer->removeChild(card);
    _tableCards.eraseObject(card);

    // Animate to face-up position
    card->setFaceUp(true);
    card->setPosition(_bottomLayer->convertToNodeSpace(worldPos));
    _bottomLayer->addChild(card);

    auto move = MoveTo::create(0.25f, kFaceUpPos);
    auto cb = CallFunc::create([this, card]() {
        placeFaceUpCard(card);
        _faceUpCard = card;
        refreshHighlights();
        checkGameEnd();
    });
    card->runAction(Sequence::create(move, cb, nullptr));
    card->release();
}

// --- Undo ---
void GameScene::onUndo(Ref*) {
    if (_gameOver) return;
    if (_undoRecords.empty()) return;

    auto undo = _undoRecords.back();
    // Read data BEFORE popBack — popBack may delete the UndoRecord
    Card* moved = undo->movedCard;
    Card* prev = undo->prevFaceUp;
    int type = undo->type;
    _undoRecords.popBack();

    if (type == UndoRecord::DRAW_FLIP) {
        // moved card came from draw pile, goes back there
        moved->retain();
        _bottomLayer->removeChild(moved);
        moved->setFaceUp(false);

        // Put back on draw pile
        float y = kDrawPilePos.y + _drawPile.size() * kDrawOffsetY;
        moved->setPosition(Vec2(kDrawPilePos.x, y));
        _bottomLayer->addChild(moved);
        _drawPile.pushBack(moved);
        moved->release();

        // Restore previous face-up
        if (prev) {
            placeFaceUpCard(prev);
        }
        _faceUpCard = prev;
    } else {
        // TABLE_MATCH: moved came from table, goes back to table
        moved->retain();
        _bottomLayer->removeChild(moved);

        Vec2 worldPos = _bottomLayer->convertToWorldSpace(moved->getPosition());
        moved->setPosition(_tableLayer->convertToNodeSpace(worldPos));
        _tableLayer->addChild(moved);
        _tableCards.pushBack(moved);

        auto moveBack = MoveTo::create(0.25f, moved->getOriginalPosition());
        auto cb = CallFunc::create([this, moved]() {
            moved->setFaceUp(true);
            refreshHighlights();
        });
        moved->runAction(Sequence::create(moveBack, cb, nullptr));
        moved->release();

        // Restore previous face-up
        if (prev) {
            placeFaceUpCard(prev);
        }
        _faceUpCard = prev;
    }

    if (_movesUsed > 0) _movesUsed--;
    updateMoveLabel();
    refreshHighlights();
}

// --- Highlight matching table cards ---
void GameScene::refreshHighlights() {
    if (!_faceUpCard) return;
    int targetVal = _faceUpCard->getValue();

    for (auto card : _tableCards) {
        int val = card->getValue();
        bool m = (val == targetVal - 1) || (val == targetVal + 1);
        card->showHighlight(m);
    }
}

// --- Win/Lose ---
void GameScene::checkGameEnd() {
    if (_tableCards.empty()) {
        _gameOver = true;
        auto label = Label::createWithTTF("YOU WIN!", "fonts/arial.ttf", 72);
        label->setPosition(Vec2(kDesignW / 2, kDesignH / 2));
        label->setColor(Color3B(255, 215, 0));
        this->addChild(label, 10);
        return;
    }
    if (_movesUsed >= _maxMoves) {
        _gameOver = true;
        auto label = Label::createWithTTF("GAME OVER", "fonts/arial.ttf", 72);
        label->setPosition(Vec2(kDesignW / 2, kDesignH / 2));
        label->setColor(Color3B(255, 80, 80));
        this->addChild(label, 10);
    }
}
