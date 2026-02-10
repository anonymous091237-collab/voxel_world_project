#pragma once
#include "input_layer.h"

class App; // forward declaration

class GameplayLayer : public InputLayer {
public:
    GameplayLayer(App& app) : m_app(app) {}

    bool OnAction(const ActionEvent& ae) override;

private:
    App& m_app;
};
