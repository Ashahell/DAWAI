#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Project.h"
#include "../engine/AudioEngine.h"

class RoutingGraphView : public juce::Component,
                         private juce::MouseListener {
public:
    RoutingGraphView(Project& project, AudioEngine& engine);
    ~RoutingGraphView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    enum class NodeType { Track, Bus, Plugin, HardwareIn, HardwareOut };

    struct Node {
        juce::String id;
        NodeType type;
        juce::Point<float> position;
        juce::String name;
        juce::Colour color;

        std::vector<juce::String> inputs;
        std::vector<juce::String> outputs;
    };

    struct Cable {
        juce::String sourceNode;
        juce::String sourcePort;
        juce::String destNode;
        juce::String destPort;
        juce::Colour color;
        float level = 0.0f;
    };

    void addNode(const Node& node);
    void removeNode(const juce::String& id);
    void addCable(const Cable& cable);
    void removeCable(const juce::String& source, const juce::String& dest);

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    void rebuildFromEngine();

private:
    Project& project;
    AudioEngine& engine;

    std::vector<Node> nodes;
    std::vector<Cable> cables;

    Node* findNodeAt(juce::Point<float> pos);
    juce::String* findPortAt(juce::Point<float> pos, bool& isOutput);

    Node* draggedNode = nullptr;
    juce::Point<float> dragOffset;

    juce::String cableStartNode;
    juce::String cableStartPort;
    bool isCreatingCable = false;
    juce::Point<float> cableEndPos;

    static constexpr float nodeWidth = 120.0f;
    static constexpr float nodeHeight = 80.0f;
    static constexpr float portRadius = 8.0f;
    static constexpr float headerHeight = 24.0f;

    void autoLayout();
    juce::Rectangle<float> getNodeBounds(const Node& node) const;
    juce::Path getCablePath(const juce::Point<float>& start, const juce::Point<float>& end) const;
    juce::Point<float> getPortPosition(const Node& node, const juce::String& port, bool isOutput);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoutingGraphView)
};

inline RoutingGraphView::RoutingGraphView(Project& proj, AudioEngine& eng)
    : project(proj), engine(eng) {
    
    setOpaque(true);
    addMouseListener(this, true);
    rebuildFromEngine();
}

inline RoutingGraphView::~RoutingGraphView() {
}

inline void RoutingGraphView::rebuildFromEngine() {
    nodes.clear();
    cables.clear();

    auto tracks = project.getTracks();
    int trackIndex = 0;

    for (int i = 0; i < tracks.getNumChildren(); ++i) {
        auto track = tracks.getChild(i);
        juce::String trackId = track.getProperty("id").toString();
        juce::String trackName = track.getProperty("name").toString();

        Node node;
        node.id = trackId;
        node.type = NodeType::Track;
        node.name = trackName.isNotEmpty() ? trackName : "Track " + juce::String(trackIndex + 1);
        
        juce::var colorVar = track.getProperty("color");
        if (colorVar.isString()) {
            node.color = juce::Colour::fromString(colorVar.toString());
        } else {
            node.color = juce::Colours::blue;
        }

        node.inputs.push_back("In");
        node.outputs.push_back("Out");
        
        nodes.push_back(node);
        ++trackIndex;
    }

    Node masterNode;
    masterNode.id = "master";
    masterNode.type = NodeType::Bus;
    masterNode.name = "Master";
    masterNode.color = juce::Colours::darkgrey;
    masterNode.inputs.push_back("L");
    masterNode.inputs.push_back("R");
    nodes.push_back(masterNode);

    auto layout = getLocalBounds();
    autoLayout();
}

inline void RoutingGraphView::autoLayout() {
    const float marginX = 50.0f;
    const float marginY = 50.0f;
    const float spacingX = 180.0f;
    const float spacingY = 120.0f;

    int cols = 3;
    int col = 0;
    int row = 0;

    for (auto& node : nodes) {
        if (node.type == NodeType::HardwareIn || node.type == NodeType::HardwareOut) continue;

        node.position.x = marginX + col * spacingX;
        node.position.y = marginY + row * spacingY;

        col++;
        if (col >= cols) {
            col = 0;
            row++;
        }
    }

    for (auto& node : nodes) {
        if (node.type == NodeType::HardwareIn) {
            node.position.x = marginX;
            node.position.y = marginY + 150.0f;
        } else if (node.type == NodeType::HardwareOut) {
            node.position.x = marginX + 2 * spacingX;
            node.position.y = marginY + 150.0f;
        }
    }
}

inline void RoutingGraphView::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xFF1E1E1E));

    g.setColour(juce::Colour(0xFF3E3E3E));
    for (int x = 0; x < getWidth(); x += 40) {
        g.drawVerticalLine(x, 0.0f, (float)getHeight());
    }
    for (int y = 0; y < getHeight(); y += 40) {
        g.drawHorizontalLine(y, 0.0f, (float)getWidth());
    }

    for (const auto& cable : cables) {
        const Node* srcNode = nullptr;
        const Node* dstNode = nullptr;

        for (const auto& n : nodes) {
            if (n.id == cable.sourceNode) srcNode = &n;
            if (n.id == cable.destNode) dstNode = &n;
        }

        if (srcNode && dstNode) {
            auto start = getPortPosition(*srcNode, cable.sourcePort, true);
            auto end = getPortPosition(*dstNode, cable.destPort, false);

            auto path = getCablePath(start, end);
            g.setColour(cable.color.withAlpha(0.8f));
            g.strokePath(path, juce::PathStrokeType(2.0f));
        }
    }

    if (isCreatingCable && cableStartNode.isNotEmpty()) {
        for (const auto& n : nodes) {
            if (n.id == cableStartNode) {
                auto start = getPortPosition(n, cableStartPort, true);
                auto path = getCablePath(start, cableEndPos);
                g.setColour(juce::Colours::lightgrey.withAlpha(0.6f));
                g.strokePath(path, juce::PathStrokeType(2.0f, juce::PathStrokeType::dashed));
                break;
            }
        }
    }

    for (const auto& node : nodes) {
        auto bounds = getNodeBounds(node);

        g.setColour(node.color.darker(0.3f));
        g.fillRoundedRectangle(bounds, 8.0f);

        g.setColour(node.color);
        g.fillRoundedRectangle(bounds.removeFromTop(headerHeight), 8.0f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(12.0f, juce::Font::bold));
        g.drawText(node.name, bounds.removeFromTop(headerHeight),
                    juce::Justification::centred, false);

        g.setColour(juce::Colour(0xFF5E5E5E));
        g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

        float inputY = bounds.getY() + 20.0f;
        for (size_t i = 0; i < node.inputs.size(); ++i) {
            auto portPos = bounds.getBottomLeft().translated(0.0f, -inputY + (float)i * 20.0f);
            portPos.x -= portRadius;

            g.setColour(juce::Colours::white);
            g.fillEllipse(portPos.x - portRadius, portPos.y - portRadius, portRadius * 2, portRadius * 2);

            g.setFont(juce::Font(10.0f));
            g.drawText(node.inputs[i], portPos.x - 30, portPos.y - 6, 25, 12, juce::Justification::right);
        }

        float outputY = bounds.getY() + 20.0f;
        for (size_t i = 0; i < node.outputs.size(); ++i) {
            auto portPos = bounds.getBottomRight().translated(0.0f, -outputY + (float)i * 20.0f);
            portPos.x += portRadius;

            g.setColour(juce::Colours::white);
            g.fillEllipse(portPos.x - portRadius, portPos.y - portRadius, portRadius * 2, portRadius * 2);

            g.setFont(juce::Font(10.0f));
            g.drawText(node.outputs[i], portPos.x + 5, portPos.y - 6, 25, 12, juce::Justification::left);
        }
    }
}

inline void RoutingGraphView::resized() {
    autoLayout();
}

inline void RoutingGraphView::addNode(const Node& node) {
    nodes.push_back(node);
    repaint();
}

inline void RoutingGraphView::removeNode(const juce::String& id) {
    nodes.erase(std::remove_if(nodes.begin(), nodes.end(),
        [&id](const Node& n) { return n.id == id; }), nodes.end());
    cables.erase(std::remove_if(cables.begin(), cables.end(),
        [&id](const Cable& c) { return c.sourceNode == id || c.destNode == id; }), cables.end());
    repaint();
}

inline void RoutingGraphView::addCable(const Cable& cable) {
    cables.push_back(cable);
    repaint();
}

inline void RoutingGraphView::removeCable(const juce::String& source, const juce::String& dest) {
    cables.erase(std::remove_if(cables.begin(), cables.end(),
        [&source, &dest](const Cable& c) {
            return c.sourceNode == source && c.destNode == dest;
        }), cables.end());
    repaint();
}

inline void RoutingGraphView::mouseDown(const juce::MouseEvent& e) {
    if (e.mods.isRightButtonDown()) {
        auto pos = e.position.toFloat();

        bool isOutput;
        auto* port = findPortAt(pos, isOutput);

        if (port && isOutput) {
            cableStartNode = "";
            for (const auto& n : nodes) {
                for (const auto& p : n.outputs) {
                    auto portPos = getPortPosition(n, p, true);
                    if ((pos - portPos).length() < 20.0f) {
                        cableStartNode = n.id;
                        cableStartPort = p;
                        break;
                    }
                }
            }

            if (cableStartNode.isNotEmpty()) {
                isCreatingCable = true;
                cableEndPos = pos;
            }
        }
        return;
    }

    for (auto& node : nodes) {
        auto bounds = getNodeBounds(node);
        if (bounds.contains(e.position.toFloat())) {
            draggedNode = &node;
            dragOffset = e.position.toFloat() - node.position;
            return;
        }
    }
}

inline void RoutingGraphView::mouseDrag(const juce::MouseEvent& e) {
    if (isCreatingCable) {
        cableEndPos = e.position.toFloat();
        repaint();
        return;
    }

    if (draggedNode != nullptr) {
        auto newPos = e.position.toFloat() - dragOffset;
        newPos.x = juce::jmax(0.0f, newPos.x);
        newPos.y = juce::jmax(0.0f, newPos.y);

        for (auto& node : nodes) {
            if (node.id == draggedNode->id) {
                node.position = newPos;
                break;
            }
        }
        repaint();
    }
}

inline void RoutingGraphView::mouseUp(const juce::MouseEvent& e) {
    if (isCreatingCable) {
        bool isOutput;
        auto* port = findPortAt(e.position.toFloat(), isOutput);

        if (port && !isOutput) {
            for (const auto& n : nodes) {
                for (const auto& p : n.inputs) {
                    auto portPos = getPortPosition(n, p, false);
                    if ((e.position.toFloat() - portPos).length() < 20.0f) {
                        Cable newCable;
                        newCable.sourceNode = cableStartNode;
                        newCable.sourcePort = cableStartPort;
                        newCable.destNode = n.id;
                        newCable.destPort = p;
                        newCable.color = juce::Colours::cyan;
                        addCable(newCable);
                        break;
                    }
                }
            }
        }

        isCreatingCable = false;
        cableStartNode.clear();
        repaint();
    }

    draggedNode = nullptr;
}

inline RoutingGraphView::Node* RoutingGraphView::findNodeAt(juce::Point<float> pos) {
    for (auto& node : nodes) {
        if (getNodeBounds(node).contains(pos)) {
            return &node;
        }
    }
    return nullptr;
}

inline juce::String* RoutingGraphView::findPortAt(juce::Point<float> pos, bool& isOutput) {
    for (const auto& node : nodes) {
        for (const auto& port : node.inputs) {
            auto portPos = getPortPosition(node, port, false);
            if ((pos - portPos).length() < 15.0f) {
                isOutput = false;
                return const_cast<juce::String*>(&node.inputs[0]);
            }
        }
        for (const auto& port : node.outputs) {
            auto portPos = getPortPosition(node, port, true);
            if ((pos - portPos).length() < 15.0f) {
                isOutput = true;
                return const_cast<juce::String*>(&node.outputs[0]);
            }
        }
    }
    return nullptr;
}

inline juce::Rectangle<float> RoutingGraphView::getNodeBounds(const Node& node) const {
    return juce::Rectangle<float>(node.position.x, node.position.y, nodeWidth, nodeHeight);
}

inline juce::Point<float> RoutingGraphView::getPortPosition(const Node& node, const juce::String& port, bool isOutput) {
    auto bounds = getNodeBounds(node);

    if (isOutput) {
        float yOffset = headerHeight + 20.0f;
        for (size_t i = 0; i < node.outputs.size(); ++i) {
            if (node.outputs[i] == port) {
                return bounds.getBottomRight().translated(0.0f, -yOffset + (float)i * 20.0f);
            }
        }
    } else {
        float yOffset = headerHeight + 20.0f;
        for (size_t i = 0; i < node.inputs.size(); ++i) {
            if (node.inputs[i] == port) {
                return bounds.getBottomLeft().translated(0.0f, -yOffset + (float)i * 20.0f);
            }
        }
    }

    return bounds.getCentre();
}

inline juce::Path RoutingGraphView::getCablePath(const juce::Point<float>& start, const juce::Point<float>& end) const {
    juce::Path path;
    path.startNewSubPath(start);

    float controlOffset = (end.x - start.x) * 0.5f;
    auto c1 = start.translated(controlOffset, 0.0f);
    auto c2 = end.translated(-controlOffset, 0.0f);

    path.cubicTo(c1, c2, end);
    return path;
}
