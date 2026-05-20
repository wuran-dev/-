#pragma once
#include "cocos2d.h"
#include "Card.h"

struct UndoRecord : public cocos2d::Ref {
    enum Type { DRAW_FLIP, TABLE_MATCH };
    Type type;
    Card* movedCard;     // the card that became face-up
    Card* prevFaceUp;    // the card that was face-up before (null if none)
};

class GameScene : public cocos2d::Scene {
public:
    static cocos2d::Scene* createScene();
    CREATE_FUNC(GameScene);
    virtual bool init() override;

private:
    bool loadLevel(const std::string& filePath);
    void buildTableCards();
    void buildBottomUI();
    void placeFaceUpCard(Card* card);          // position a card in the face-up slot
    void flipFromDrawPile();                   // click draw pile -> flip top to face-up
    void tryMatchTableCard(Card* card);        // click table card -> match +/-1 -> move to face-up
    void refreshHighlights();
    void checkGameEnd();
    void updateMoveLabel();

    bool onTouchBegan(cocos2d::Touch* touch, cocos2d::Event* event);
    void onUndo(cocos2d::Ref*);

    cocos2d::Vector<Card*> _tableCards;    // table/playfield cards
    cocos2d::Vector<Card*> _drawPile;      // face-down draw pile (back=top of stack to flip)
    Card* _faceUpCard = nullptr;           // single face-up card (the matching target)

    cocos2d::Vector<UndoRecord*> _undoRecords;

    cocos2d::Layer* _tableLayer = nullptr;
    cocos2d::Layer* _bottomLayer = nullptr;
    cocos2d::Label* _moveLabel = nullptr;
    cocos2d::Label* _faceUpLabel = nullptr;
    cocos2d::Label* _drawCountLabel = nullptr;

    int _maxMoves = 0;
    int _movesUsed = 0;
    bool _gameOver = false;

    static const float kTableHeight;
    static const float kBottomHeight;
    static const float kDesignW;
    static const float kDesignH;
};
