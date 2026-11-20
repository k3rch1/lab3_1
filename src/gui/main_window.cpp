#include <QInputDialog>
#include <QWidget>
#include <QComboBox>

#include "main_window.hpp"
#include "stack.hpp"
#include "binary_search_tree.hpp"

MainWindow::MainWindow() {
    auto* central = new QWidget;
    auto* main_layout = new QHBoxLayout;

    auto* left_panel = new QVBoxLayout;
    auto* type_box = new QComboBox;
    type_box->addItem("tree");
    type_box->addItem("set");

    auto* create_button = new QPushButton("create");
    tree_list = new QListWidget;
    set_list = new QListWidget;

    left_panel->addWidget(type_box);
    left_panel->addWidget(create_button);
    left_panel->addWidget(tree_list);
    left_panel->addWidget(set_list);

    workspace = new QWidget;
    workspace->hide();

    auto* right_layout = new QVBoxLayout;
    auto* buttons_layout = new QHBoxLayout;

    input = new QLineEdit;

    tree_controls = new QWidget;
    tree_element_controls = new QWidget;
    tree_controls->hide();
    tree_element_controls->hide();
    auto* tree_layout = new QHBoxLayout;
    auto* tree_element_controls_layout = new QHBoxLayout;

    set_controls = new QWidget;
    set_element_controls = new QWidget;
    set_controls->hide();
    set_element_controls->hide();
    auto* set_layout = new QHBoxLayout;
    auto* set_element_controls_layout = new QHBoxLayout;

    auto* tree_insert_button = new QPushButton("insert");
    auto* tree_remove_button = new QPushButton("remove");
    auto* tree_delete_button = new QPushButton("delete struct");
    auto* tree_subtree_button = new QPushButton("create subtree");
    auto* tree_balance_button = new QPushButton("balance");

    buttons_layout->addWidget(input);
    buttons_layout->addWidget(tree_controls);
    buttons_layout->addWidget(tree_element_controls);
    buttons_layout->addWidget(set_controls);
    buttons_layout->addWidget(set_element_controls);
    tree_layout->addWidget(tree_insert_button);
    tree_layout->addWidget(tree_balance_button);
    tree_layout->addWidget(tree_delete_button);
    tree_element_controls_layout->addWidget(tree_remove_button);
    tree_element_controls_layout->addWidget(tree_subtree_button);

    tree_controls->setLayout(tree_layout);
    tree_element_controls->setLayout(tree_element_controls_layout);

    auto* set_insert_button = new QPushButton("insert");
    auto* set_remove_button = new QPushButton("remove");
    auto* set_delete_button = new QPushButton("delete struct");

    set_layout->addWidget(set_insert_button);
    set_layout->addWidget(set_delete_button);
    set_element_controls_layout->addWidget(set_remove_button);

    set_controls->setLayout(set_layout);
    set_element_controls->setLayout(set_element_controls_layout);

    elements_layout = new QVBoxLayout;
    elements_layout->setSpacing(10);

    right_layout->addLayout(buttons_layout);
    right_layout->addLayout(elements_layout);
    workspace->setLayout(right_layout);

    main_layout->addLayout(left_panel, 1);
    main_layout->addWidget(workspace, 4);
    central->setLayout(main_layout);
    setCentralWidget(central);

    connect(create_button, &QPushButton::clicked, [this, type_box]() {
        if (type_box->currentText() == "tree") create_tree();
        else if (type_box->currentText() == "set") create_set();
    });

    connect(tree_list, &QListWidget::currentRowChanged, [this](int row) {
        if (row < 0) return;

        set_list->setCurrentRow(-1);

        current_type = selected_type::tree;
        has_selected_element = false;

        tree_controls->show();
        tree_element_controls->hide();
        set_controls->hide();
        set_element_controls->hide();

        redraw_workspace();
    });

    connect(set_list, &QListWidget::currentRowChanged, [this](int row) {
        if (row < 0) return;

        tree_list->setCurrentRow(-1);

        current_type = selected_type::set;
        has_selected_element = false;

        set_controls->show();
        set_element_controls->hide();
        tree_controls->hide();
        tree_element_controls->hide();

        redraw_workspace();
    });

    connect(tree_insert_button, &QPushButton::clicked, [this]() {
        auto index = tree_list->currentRow();
        if (index < 0 || index >= trees.size()) return;

        bool ok;
        int value = input->text().toInt(&ok);
        if (!ok) return;

        trees[index]->insert(value);
        input->clear();
        redraw_workspace();
    });

    connect(set_insert_button, &QPushButton::clicked, [this]() {
        auto index = set_list->currentRow();
        if (index < 0 || index >= sets.size()) return;

        bool ok;
        int value = input->text().toInt(&ok);
        if (!ok) return;

        sets[index]->insert(value);
        redraw_workspace();
    });

    connect(tree_balance_button, &QPushButton::clicked, [this]() {
        auto index = tree_list->currentRow();
        if (index < 0 || index >= trees.size()) return;

        trees[index]->balance();
        redraw_workspace();
    });

    connect(tree_delete_button, &QPushButton::clicked, [this]() {
        auto index = tree_list->currentRow();
        if (index < 0 || index >= trees.size()) return;

        delete trees[index];
        trees.remove(index);

        has_selected_element = false;
        redraw_trees();

        if (trees.empty()) {
            current_type = selected_type::none;
            tree_controls->hide();
            tree_element_controls->hide();
            workspace->hide();
        }
        else {
            tree_list->setCurrentRow(
                std::min(index, static_cast<int>(trees.size()) - 1)
            );
        }
    });

    connect(tree_remove_button, &QPushButton::clicked, [this]() {
        auto index = tree_list->currentRow();
        if (index < 0 || index >= trees.size() || !has_selected_element) return;

        if (!trees[index]->remove(selected_element)) return;

        has_selected_element = false;
        tree_controls->show();
        tree_element_controls->hide();

        redraw_workspace();
    });

    connect(tree_subtree_button, &QPushButton::clicked, [this]() {
        auto index = tree_list->currentRow();
        if (index < 0 || index >= trees.size() || !has_selected_element) return;

        auto* subtree = new binary_search_tree<int>(
            trees[index]->extract_subtree(selected_element)
        );

        trees.append(subtree);

        has_selected_element = false;

        redraw_trees();
        tree_list->setCurrentRow(trees.size() - 1);
    });

    connect(set_delete_button, &QPushButton::clicked, [this]() {
        auto index = set_list->currentRow();
        if (index < 0 || index >= sets.size()) return;

        delete sets[index];
        sets.remove(index);

        has_selected_element = false;
        redraw_sets();

        if (sets.empty()) {
            current_type = selected_type::none;
            set_controls->hide();
            set_element_controls->hide();
            workspace->hide();
        }
        else {
            set_list->setCurrentRow(
                std::min(index, static_cast<int>(sets.size()) - 1)
            );
        }
    });

    connect(set_remove_button, &QPushButton::clicked, [this]() {
        auto index = set_list->currentRow();
        if (index < 0 || index >= sets.size() || !has_selected_element) return;

        if (!sets[index]->remove(selected_element)) return;

        has_selected_element = false;
        set_controls->show();
        set_element_controls->hide();

        redraw_workspace();
    });

    resize(1200, 600);
}

MainWindow::~MainWindow() {
    for (auto s : sets) delete s;
    for (auto t : trees) delete t;
}

void MainWindow::create_tree() {
    trees.append(new binary_search_tree<int>);
    redraw_trees();
    tree_list->setCurrentRow(trees.size() - 1);
}

void MainWindow::create_set() {
    sets.append(new set<int>);
    redraw_sets();
    set_list->setCurrentRow(sets.size() - 1);
}

void MainWindow::redraw_trees() {
    tree_list->clear();
    for (auto i = 0; i < trees.size(); ++i) {
        QString name = QString("tree %1").arg(i);
        tree_list->addItem(name);
    }
}

void MainWindow::redraw_sets() {
    set_list->clear();
    for (auto i = 0; i < sets.size(); ++i) {
        QString name = QString("set %1").arg(i);
        set_list->addItem(name);
    }
}

void MainWindow::redraw_workspace() {
    while (elements_layout->count()) {
        auto* item = elements_layout->takeAt(0);
        auto* level = item->layout();

        while (level && level->count()) {
            auto* child = level->takeAt(0);

            if (child->widget())
                delete child->widget();

            delete child;
        }

        delete item;
    }

    if (current_type == selected_type::tree) {
        auto t_index = tree_list->currentRow();

        if (t_index < 0 || t_index >= trees.size()) {
            workspace->hide();
            return;
        }
        
        workspace->show();
        auto* tree = trees[t_index];

        struct path_element {
            int value;
            size_t depth;
        };

        stack<array_sequence, path_element> path;
        array_sequence<QHBoxLayout*> levels;

        tree->traverse([&](const int& value) {
            size_t depth = 0;

            if (path.empty()) {
                depth = 0;
            }
            else if (value < path.top().value) {
                depth = path.top().depth + 1;
            }
            else {
                path_element parent;

                while (!path.empty() && value > path.top().value) {
                    parent = path.top();
                    path.pop();
                }

                depth = parent.depth + 1;
            }

            path.push({value, depth});

            while (levels.size() <= depth) {
                auto* level = new QHBoxLayout;

                level->addStretch();
                level->addStretch();

                levels.append(level);
                elements_layout->addLayout(level);
            }

            auto* button = new QPushButton(QString::number(value));
            button->setFixedSize(60, 60);

            if (has_selected_element && value == selected_element) button->setStyleSheet("background-color: #17B317;");

            connect(button, &QPushButton::clicked, [this, value]() {
                if (has_selected_element && selected_element == value) {
                    has_selected_element = false;
                    tree_controls->show();
                    tree_element_controls->hide();
                }
                else {
                    selected_element = value;
                    has_selected_element = true;
                    tree_controls->hide();
                    tree_element_controls->show();
                }

                redraw_workspace();
            });

            levels[depth]->insertWidget(levels[depth]->count() - 1, button);

        }, binary_search_tree<int>::traversal_order::KLP);
    }
    else if (current_type == selected_type::set) {
        auto s_index = set_list->currentRow();

        if (s_index < 0 || s_index >= sets.size()) {
            workspace->hide();
            return;
        }

        workspace->show();
        auto* current_set = sets[s_index];

        auto* level = new QHBoxLayout;
        level->addStretch();

        current_set->traverse([&](const int& value) {
            auto* button = new QPushButton(QString::number(value));
            button->setFixedSize(60, 60);

            if (has_selected_element && value == selected_element)
                button->setStyleSheet("background-color: #17B317;");

            connect(button, &QPushButton::clicked, [this, value]() {
                if (has_selected_element && selected_element == value) {
                    has_selected_element = false;
                    set_controls->show();
                    set_element_controls->hide();
                }
                else {
                    selected_element = value;
                    has_selected_element = true;
                    set_controls->hide();
                    set_element_controls->show();
                }

                redraw_workspace();
            });

            level->addWidget(button);

        }, binary_search_tree<int>::traversal_order::LKP);

        level->addStretch();
        elements_layout->addLayout(level);
    }
    else {
        workspace->hide();
        return;
    }
}