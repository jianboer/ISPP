#include "MainWindow.h"
#include "AIS_Shape.hxx"
#include "RobotLink.h"
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPannel.h"
#include "SARibbonMenu.h"
#include "SARibbonApplicationButton.h"

#include <BRepBuilderAPI_Transform.hxx>
#include <Standard_Failure.hxx>
#include <QFileDialog>
#include <QMessageBox>
#include <QColorDialog>
#include <QInputDialog>
#include <QToolBar>
#include <QDockWidget>
#include <QTableView>
#include <QLabel>
#include <QGridLayout>
#include <QPushButton>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QCheckBox>
#include <QStringList>
#include <Precision.hxx>
#include <gp_Vec.hxx>
#include <QTimer>
#include <QKeySequence>
#include <algorithm>
#include <cmath>

#include <gp_Circ.hxx>
#include <gp_Sphere.hxx>
#include <Geom_Line.hxx>
#include <Geom_Circle.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <Geom_SphericalSurface.hxx>
#include <GC_MakeArcOfCircle.hxx>

#include "DesignCommand3D.h"
#include "DesignCommand.h"
#include "DrawCommand.h"
#include "TopoDS_Vertex.hxx"
#include "ModelMaker.hpp"
#include "BasicModeling.hpp"
#include "AdvanceModeling.hpp"
#include <StdSelect_BRepOwner.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <gp_Pln.hxx>
#include <gp_Cylinder.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include "MyCreation.hpp"
#include "qapplication.h"

#include <StlAPI_Reader.hxx>
#include <STEPControl_Reader.hxx>
#include <IGESControl_Reader.hxx>
#include <BRep_Builder.hxx>
#include <BRepTools.hxx>
#include <STEPControl_Writer.hxx>
#include <IGESControl_Writer.hxx>

#include "Robot.h"
#include "RobotCreator.h"

MainWindow::MainWindow(QWidget *par) :
    SARibbonMainWindow(par),
    myWorkRobot(nullptr)
{
    setWindowTitle("ISPP");
}

bool MainWindow::inputParameters(const QString& title, const QStringList& labels,
                                 QVector<double>& values, const QVector<int>& positive)
{
    QDialog dialog(this);
    dialog.setWindowTitle(title);
    QFormLayout layout(&dialog);
    QVector<QDoubleSpinBox*> inputs;
    for (int i = 0; i < values.size(); ++i) {
        auto* input = new QDoubleSpinBox(&dialog);
        input->setDecimals(4);
        input->setRange(positive.contains(i) ? 0.0001 : -1000000.0, 1000000.0);
        input->setValue(values[i]);
        layout.addRow(labels[i], input);
        inputs.append(input);
    }
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons.button(QDialogButtonBox::Ok)->setText("应用");
    buttons.button(QDialogButtonBox::Cancel)->setText("取消");
    layout.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return false;
    for (int i = 0; i < inputs.size(); ++i) values[i] = inputs[i]->value();
    return true;
}

void MainWindow::createNumericShape(int type)
{
    occWidget->stopActionHandler();
    occWidget->detachManipulator();
    const QStringList titles = {"参数球", "参数圆锥／圆台", "参数圆环"};
    QStringList labels = {"中心 X（mm）", "中心 Y（mm）", "中心 Z（mm）"};
    QVector<double> values = {0, 0, 0};
    QVector<int> positive;
    if (type == 0) {
        labels << "半径（mm）"; values << 10; positive << 3;
    } else if (type == 1) {
        labels << "底面半径（mm）" << "顶面半径（mm；0 为圆锥）" << "高度（mm）";
        values << 20 << 0 << 50; positive << 3 << 5;
    } else {
        labels << "主半径（mm）" << "管半径（mm）";
        values << 30 << 5; positive << 3 << 4;
    }
    if (type != 0) {
        labels << "轴向 X" << "轴向 Y" << "轴向 Z";
        values << 0 << 0 << 1;
    }
    while (inputParameters(titles[type], labels, values, positive)) {
        try {
            const gp_Pnt center(values[0], values[1], values[2]);
            Handle(AIS_Shape) result;
            if (type == 0) result = ModelMaker::make_sphere(center, values[3]);
            else {
                const int offset = type == 1 ? 6 : 5;
                const gp_Vec vector(values[offset], values[offset + 1], values[offset + 2]);
                if (vector.Magnitude() <= Precision::Confusion()) {
                    QMessageBox::warning(this, "参数无效", "轴向向量不能为零。"); continue;
                }
                if (type == 1) {
                    if (values[4] < 0 || std::abs(values[3] - values[4]) <= Precision::Confusion()) {
                        QMessageBox::warning(this, "参数无效", "顶面半径不能为负，且不能等于底面半径；等径请使用圆柱。");
                        continue;
                    }
                    result = ModelMaker::make_cone(center, values[3], values[4], values[5], gp_Dir(vector));
                } else {
                    if (values[4] >= values[3]) {
                        QMessageBox::warning(this, "参数无效", "管半径必须小于主半径。"); continue;
                    }
                    result = ModelMaker::make_torus(center, values[3], values[4], gp_Dir(vector));
                }
            }
            if (result.IsNull() || result->Shape().IsNull()) {
                QMessageBox::warning(this, "创建失败", "请检查输入尺寸。"); continue;
            }
            occWidget->GetContext()->Display(result, true);
            m_displayedShapes.append(result);
            occWidget->GetView()->FitAll();
            entityInfo->setText(titles[type] + "创建完成。");
            recordHistory();
            return;
        } catch (const Standard_Failure&) {
            QMessageBox::warning(this, "创建失败", "无法生成模型，请检查输入参数。");
        }
    }
}

void MainWindow::createNumericCurve(int type)
{
    occWidget->stopActionHandler();
    occWidget->detachManipulator();
    const QString title = type == 0 ? "参数圆" : "参数椭圆";
    QStringList labels = {"中心 X（mm）", "中心 Y（mm）", "中心 Z（mm）"};
    QVector<double> values = {0, 0, 0};
    QVector<int> positive = {3};
    if (type == 0) { labels << "半径（mm）"; values << 10; }
    else {
        labels << "长半径（mm）" << "短半径（mm）";
        values << 20 << 10; positive << 4;
    }
    const int axisIndex = values.size();
    labels << "平面法向 X" << "平面法向 Y" << "平面法向 Z";
    values << 0 << 0 << 1;
    if (type == 1) {
        labels << "长轴方向 X" << "长轴方向 Y" << "长轴方向 Z";
        values << 1 << 0 << 0;
    }
    while (inputParameters(title, labels, values, positive)) {
        try {
            const gp_Pnt center(values[0], values[1], values[2]);
            const gp_Vec normal(values[axisIndex], values[axisIndex + 1], values[axisIndex + 2]);
            if (normal.Magnitude() <= Precision::Confusion()) {
                QMessageBox::warning(this, "参数无效", "平面法向不能为零。"); continue;
            }
            Handle(AIS_Shape) result;
            if (type == 0) result = ModelMaker::make_circle(center, values[3], gp_Dir(normal));
            else {
                const gp_Vec major(values[8], values[9], values[10]);
                if (values[4] > values[3] || major.Magnitude() <= Precision::Confusion() ||
                    gp_Dir(normal).IsParallel(gp_Dir(major), Precision::Angular())) {
                    QMessageBox::warning(this, "参数无效", "短半径不能大于长半径，长轴方向不能为零或平行于法向。");
                    continue;
                }
                result = ModelMaker::make_elips(center, values[3], values[4], gp_Dir(normal), gp_Dir(major));
            }
            if (result.IsNull() || result->Shape().IsNull()) {
                QMessageBox::warning(this, "创建失败", "无法生成有效曲线。"); continue;
            }
            occWidget->GetContext()->Display(result, true);
            m_displayedShapes.append(result);
            occWidget->GetView()->FitAll();
            entityInfo->setText(title + "创建完成。");
            recordHistory();
            return;
        } catch (const Standard_Failure&) {
            QMessageBox::warning(this, "创建失败", "无法生成曲线，请检查输入参数。");
        }
    }
}

void MainWindow::applyNumericDesign(int type)
{
    occWidget->stopActionHandler();
    occWidget->detachManipulator();
    const auto context = occWidget->GetContext();
    context->InitSelected();
    if (context->NbSelected() != 1 || !context->HasSelectedShape()) {
        QMessageBox::information(this, "选择模型", "请先选择一个目标模型；离散功能请选择一条边。"); return;
    }
    const TopoDS_Shape selected = context->SelectedShape();
    Handle(AIS_Shape) source = Handle(AIS_Shape)::DownCast(context->SelectedInteractive());
    if (source.IsNull()) return;
    if (type == 3) {
        if (selected.ShapeType() != TopAbs_EDGE) {
            QMessageBox::information(this, "选择边", "请使用选择边模式选中一条曲线边。"); return;
        }
        bool accepted = false;
        const int count = QInputDialog::getInt(this, "自定义离散", "离散点数", 16, 2, 10000, 1, &accepted);
        if (!accepted) return;
        try {
            const auto points = BasicModeling::disperse(selected, count);
            if (points.isEmpty()) {
                QMessageBox::warning(this, "离散失败", "所选边没有可用的曲线。"); return;
            }
            for (const auto& point : points) {
                Handle(AIS_Shape) object = ModelMaker::make_point(point);
                context->Display(object, false);
                m_displayedShapes.append(object);
            }
            context->UpdateCurrentViewer();
            entityInfo->setText(QString("已按参数均匀离散成 %1 个点。").arg(points.size()));
            recordHistory();
        } catch (const Standard_Failure&) {
            QMessageBox::warning(this, "离散失败", "无法离散所选曲线。");
        }
        return;
    }
    if (!selected.IsPartner(source->Shape())) {
        QMessageBox::information(this, "选择模型", "请重置选择，再选中一个完整模型。"); return;
    }

    QString title;
    QStringList labels;
    QVector<double> values;
    QVector<int> positive;
    int mirrorMode = 0;
    if (type == 0) {
        title = "自定义缩放";
        labels = QStringList{"中心 X（mm）", "中心 Y（mm）", "中心 Z（mm）", "缩放比例"};
        values = {0, 0, 0, 1.2}; positive = {3};
    } else if (type == 1) {
        title = "自定义偏置"; labels = QStringList{"偏置距离（mm；正值向外）"}; values = {1};
    } else {
        bool accepted = false;
        const QStringList modes = {"关于轴对称", "关于平面对称"};
        const QString mode = QInputDialog::getItem(this, "自定义镜像", "对称方式", modes, 0, false, &accepted);
        if (!accepted) return;
        mirrorMode = modes.indexOf(mode);
        title = "自定义镜像";
        labels = QStringList{"基准点 X（mm）", "基准点 Y（mm）", "基准点 Z（mm）",
                  "轴方向／平面法向 X", "轴方向／平面法向 Y", "轴方向／平面法向 Z"};
        values = {0, 0, 0, 0, 0, 1};
    }
    while (inputParameters(title, labels, values, positive)) {
        try {
            TopoDS_Shape shape = selected;
            Handle(AIS_Shape) result;
            if (type == 1) {
                if (std::abs(values[0]) <= Precision::Confusion()) {
                    QMessageBox::warning(this, "参数无效", "偏置距离不能为零。"); continue;
                }
                BRepOffsetAPI_MakeOffsetShape operation;
                operation.PerformByJoin(shape, values[0], Precision::Confusion());
                if (operation.IsDone() && !operation.Shape().IsNull())
                    result = new AIS_Shape(operation.Shape());
            } else {
                gp_Trsf transform;
                const gp_Pnt center(values[0], values[1], values[2]);
                if (type == 0) transform.SetScale(center, values[3]);
                else {
                    const gp_Vec direction(values[3], values[4], values[5]);
                    if (direction.Magnitude() <= Precision::Confusion()) {
                        QMessageBox::warning(this, "参数无效", "方向向量不能为零。"); continue;
                    }
                    if (mirrorMode == 0) transform.SetMirror(gp_Ax1(center, gp_Dir(direction)));
                    else transform.SetMirror(gp_Ax2(center, gp_Dir(direction)));
                }
                BRepBuilderAPI_Transform operation(shape, transform, true);
                if (operation.IsDone()) result = new AIS_Shape(operation.Shape());
            }
            if (result.IsNull() || result->Shape().IsNull() || !BRepCheck_Analyzer(result->Shape()).IsValid()) {
                QMessageBox::warning(this, "运算失败", "当前参数无法生成有效模型，请调整参数。"); continue;
            }
            if (source->HasColor()) {
                Quantity_Color color; source->Color(color); result->SetColor(color);
            }
            context->ClearSelected(false);
            context->Erase(source, false);
            context->Display(result, true);
            m_displayedShapes.append(result);
            occWidget->GetView()->FitAll();
            entityInfo->setText(title + "完成；可撤销恢复原模型。");
            recordHistory();
            return;
        } catch (const Standard_Failure&) {
            QMessageBox::warning(this, "运算失败", "无法完成操作，请调整参数。");
        }
    }
}

void MainWindow::recordHistory()
{
    if (m_restoringHistory) return;
    const auto context = occWidget->GetContext();
    AIS_ListOfInteractive objects;
    context->ObjectsInside(objects);
    QVector<ShapeState> state;
    for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
        Handle(AIS_Shape) object = Handle(AIS_Shape)::DownCast(it.Value());
        if (object.IsNull()) continue;
        state.append({object, object->Shape(), object->LocalTransformation(), context->IsDisplayed(object)});
    }
    if (m_historyIndex >= 0) {
        const auto& previous = m_history[m_historyIndex];
        bool same = state.size() == previous.size();
        for (const auto& item : state) {
            auto found = std::find_if(previous.cbegin(), previous.cend(),
                [&item](const ShapeState& other) { return other.object == item.object; });
            if (found == previous.cend() || !found->shape.IsEqual(item.shape) || found->visible != item.visible) {
                same = false; break;
            }
            for (int row = 1; row <= 3; ++row)
                for (int col = 1; col <= 4; ++col)
                    if (std::abs(found->transform.Value(row, col) - item.transform.Value(row, col)) > 1e-12)
                        same = false;
        }
        if (same) { updateHistoryActions(); return; }
    }
    m_history.resize(m_historyIndex + 1);
    m_history.append(state);
    if (m_history.size() > 51) m_history.removeFirst();
    m_historyIndex = m_history.size() - 1;
    updateHistoryActions();
}

void MainWindow::restoreHistory(int index)
{
    if (index < 0 || index >= m_history.size()) return;
    m_restoringHistory = true;
    occWidget->stopActionHandler();
    occWidget->detachManipulator();
    const auto context = occWidget->GetContext();
    context->ClearSelected(false);
    AIS_ListOfInteractive objects;
    context->ObjectsInside(objects);
    for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
        if (!Handle(AIS_Shape)::DownCast(it.Value()).IsNull()) context->Remove(it.Value(), false);
    }
    m_displayedShapes.clear();
    for (const auto& item : m_history[index]) {
        item.object->SetShape(item.shape);
        item.object->SetLocalTransformation(item.transform);
        context->Display(item.object, false);
        if (!item.visible) context->Erase(item.object, false);
        m_displayedShapes.append(item.object);
    }
    m_historyIndex = index;
    context->UpdateCurrentViewer();
    m_restoringHistory = false;
    updateHistoryActions();
}

void MainWindow::updateHistoryActions()
{
    if (m_undoAction) m_undoAction->setEnabled(m_historyIndex > 0);
    if (m_redoAction) m_redoAction->setEnabled(m_historyIndex >= 0 && m_historyIndex + 1 < m_history.size());
}

MainWindow::~MainWindow()
{
    delete myWorkRobot;
}

void MainWindow::initFunction()
{
    occWidget = new OccWidget(this);
    setCentralWidget(occWidget);

    // 选中形状时，通过此获取选中的形状信息
    connect(occWidget, &OccWidget::selectShapeChanged, this, &MainWindow::onShapeSelected);

    // 设置信息栏
    entityInfo = new QTextEdit(this);
    entityInfo->setMinimumWidth(200);
    QDockWidget* dock = new QDockWidget(this);
    dock->setWidget(entityInfo);
    this->addDockWidget(Qt::LeftDockWidgetArea, dock);

    group3D = new QActionGroup(this);
    group3D->setExclusive(false);
    connect(occWidget, &OccWidget::sceneEdited, this, [this]() {
        QTimer::singleShot(0, this, [this]() { recordHistory(); });
    });
}

/* TODO: 完成工具栏中功能 */
void MainWindow::initToolBar()
{
    toolBar_view = new QToolBar("视图",this);
    toolBar_view->setAllowedAreas(Qt::TopToolBarArea);

    QAction *act = new QAction(QIcon(":/icons/Axo.png"),"重置视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_XposYnegZpos);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Left.png"),"左视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Xneg);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Right.png"),"右视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Xpos);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Front.png"),"前视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Yneg);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Back.png"),"后视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Ypos);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Top.png"),"顶视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Zpos);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/Bottom.png"),"底视图",this);
    act->setActionGroup(group3D);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=](){
        occWidget->GetView()->SetProj(V3d_Zneg);
        occWidget->GetView()->FitAll();
    });
    toolBar_view->addAction(act);

    toolBar_view->addSeparator();

    act = new QAction(QIcon(":/icons/view_shade.png"),"显示模式",this);
    act->setActionGroup(group3D);
    connect(act,&QAction::triggered,this,[=](){
        if(occWidget->GetContext()->DisplayMode() == AIS_Shaded)
        {
            act->setIcon(QIcon(":/icons/view_wire.png"));
            /* Your code here */
            occWidget->GetContext()->SetDisplayMode(AIS_WireFrame,Standard_True);
            act->setIcon(QIcon(":/icons/view_wire.png"));
        }
        else
        {
            act->setIcon(QIcon(":/icons/view_shade.png"));
            /* Your code here */
            occWidget->GetContext()->SetDisplayMode(AIS_Shaded,Standard_True);
            act->setIcon(QIcon(":/icons/view_shade.png"));
        }
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/color_tool.png"),"设置颜色",this);
    connect(act,&QAction::triggered,this,&MainWindow::on_setItemColor);
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/alpha.png"),"设置透明度",this);
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->GetContext()->InitSelected();
        if(occWidget->GetContext()->HasSelectedShape()) {
            double a = QInputDialog::getDouble(this, "透明度", "", 0, 0.0, 1.0);
            Handle(AIS_InteractiveObject) Current = occWidget->GetContext()->SelectedInteractive() ;
            Current->SetTransparency(a);
        }
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/hide.png"),"隐藏选中模型",this);
    connect(act,&QAction::triggered,this,&MainWindow::on_deleteSelected);
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/display.png"),"显示隐藏的模型",this);
    connect(act,&QAction::triggered,this,&MainWindow::on_displayDelete);
    toolBar_view->addAction(act);

    toolBar_view->addSeparator();

    act = new QAction(QIcon(":/icons/selectReset.png"),"重置选择",this);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(0, occWidget->GetContext());
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/selectPnt.png"),"选择点",this);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(1, occWidget->GetContext());
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/selectEdge.png"),"选择边",this);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(2, occWidget->GetContext());
    });
    toolBar_view->addAction(act);

    act = new QAction(QIcon(":/icons/selectFace.png"),"选择面",this);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(3, occWidget->GetContext());
    });
    toolBar_view->addAction(act);
    act = new QAction(QIcon(":/icons/selectSolid.png"),"选择实体",this);
    act->setActionGroup(group3D);
    connect(act,&QAction::triggered,this,[=](){
        BasicModeling::selection_activate(4, occWidget->GetContext());
    });
    toolBar_view->addAction(act);

    toolBar_view->addSeparator();
    QAction* axesAction = toolBar_view->addAction("世界坐标轴");
    axesAction->setCheckable(true);
    axesAction->setChecked(true);
    axesAction->setToolTip("原点 (0, 0, 0)，X 红、Y 绿、Z 蓝；轴线向正负方向无限延伸，箭头指向正方向。");
    connect(axesAction, &QAction::toggled, occWidget, &OccWidget::setWorldAxesVisible);
    toolBar_view->addSeparator();
    m_undoAction = toolBar_view->addAction("撤销");
    m_undoAction->setShortcut(QKeySequence::Undo);
    connect(m_undoAction, &QAction::triggered, this, [this]() {
        restoreHistory(m_historyIndex - 1);
    });
    m_redoAction = toolBar_view->addAction("重做");
    m_redoAction->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_Y), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z)});
    connect(m_redoAction, &QAction::triggered, this, [this]() {
        restoreHistory(m_historyIndex + 1);
    });
    QAction* deleteAction = toolBar_view->addAction("删除模型");
    deleteAction->setShortcut(QKeySequence::Delete);
    connect(deleteAction, &QAction::triggered, this, [this]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        const auto context = occWidget->GetContext();
        QList<Handle(AIS_InteractiveObject)> selected;
        for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
            const auto object = context->SelectedInteractive();
            if (!Handle(AIS_Shape)::DownCast(object).IsNull() && !selected.contains(object))
                selected.append(object);
        }
        context->ClearSelected(false);
        for (const auto& object : selected) {
            context->Remove(object, false);
            m_displayedShapes.removeAll(object);
        }
        context->UpdateCurrentViewer();
        recordHistory();
    });
    updateHistoryActions();
    this->addToolBar(Qt::TopToolBarArea,toolBar_view);
}

void MainWindow::initRibbon()
{
    SARibbonBar *ribbon = ribbonBar();
    ribbon->applitionButton()->setVisible(false);

    SARibbonCategory* categoryStart = ribbon->addCategoryPage("开始");
    createCategoryStart(categoryStart);
    SARibbonCategory* categoryDoc = ribbon->addCategoryPage("文件");
    createCategoryDoc(categoryDoc);
    SARibbonCategory* categoryDraw = ribbon->addCategoryPage("绘制");
    createCategoryDraw(categoryDraw);
    SARibbonCategory* categorDesign = ribbon->addCategoryPage("设计");
    createCategoryDesign(categorDesign);
    SARibbonCategory* categoryControl = ribbon->addCategoryPage("控制");
    createCategoryControl(categoryControl);
    SARibbonCategory* categoryView = ribbon->addCategoryPage("视图");
    createCategoryView(categoryView);
    SARibbonCategory* categoryHelp = ribbon->addCategoryPage("帮助");
    createCategoryHelp(categoryHelp);
    for (QAction* action : findChildren<QAction*>()) {
        if (action == m_undoAction || action == m_redoAction) continue;
        connect(action, &QAction::triggered, this, [this]() {
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    }
    recordHistory();
}

void MainWindow::createCategoryStart(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("");

    QAction* act2D = new QAction(this);
    QAction* act3D = new QAction(this);

    act2D->setIcon(QIcon(":/icons/2d.png"));
    act2D->setText("2D");
    pannel->addLargeAction(act2D);
    connect(act2D,&QAction::triggered,this,[=]() {
        occWidget->GetContext()->RemoveAll(true);
        occWidget->stopActionHandler();
        occWidget->on_changeView(false);

        act3D->setEnabled(true);
        group3D->setEnabled(false);
        act2D->setEnabled(false);
    });

    pannel->addSeparator();

    act3D->setIcon(QIcon(":/icons/3d_color.png"));
    act3D->setText("3D");
    pannel->addLargeAction(act3D);
    connect(act3D,&QAction::triggered,this,[=]() {
        occWidget->GetContext()->RemoveAll(true);
        occWidget->stopActionHandler();
        occWidget->on_changeView(true);

        act2D->setEnabled(true);
        group3D->setEnabled(true);
        act3D->setEnabled(false);
    });

#ifndef VIEW3D
    act2D->setEnabled(false);
    group3D->setEnabled(false);
#endif
}

void MainWindow::createCategoryDoc(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("");

    QAction* act = new QAction(this);
    act->setIcon(QIcon(":/icons/import.png"));
    act->setText("导入");
    pannel->addLargeAction(act);
    connect(act,&QAction::triggered,this,&MainWindow::on_importModel);

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/export.png"));
    act->setText("导出");
    pannel->addLargeAction(act);
    connect(act,&QAction::triggered,this,&MainWindow::on_exportModel);

    pannel = page->addPannel("");

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/import_robot.png"));
    act->setText("导入机器人");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    connect(act,&QAction::triggered,this,&MainWindow::on_importRobot);
}

/* TODO: 完成画图按钮功能 */
void MainWindow::createCategoryDraw(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("基础绘图");

    QAction* act = new QAction(this);
    act->setIcon(QIcon(":/icons/point.png"));
    act->setText("画点");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawPointCommand* cmd = new DrawPointCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [this](QString info, Handle(AIS_Shape) shape) {
            entityInfo->setText(info);
            m_displayedShapes.append(shape);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/line.png"));
    act->setText("画线");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawLineCommand* cmd = new DrawLineCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/circle.png"));
    act->setText("画圆");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawCircCommand* cmd = new DrawCircCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/ellipse.png"));
    act->setText("画椭圆");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawElipsCommand* cmd = new DrawElipsCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/spline.png"));
    act->setText("画样条");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawSplineCommand* cmd = new DrawSplineCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    pannel = page->addPannel("三维 · 实验参数");
    SARibbonPannel* numeric = page->addPannel("三维 · 自定义参数");


    act = new QAction(this);
    act->setIcon(QIcon(":/icons/box.png"));
    act->setText("画长方体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawBoxCommand* cmd = new DrawBoxCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    act = new QAction(QIcon(":/icons/box.png"), "参数长方体", this);
    act->setActionGroup(group3D);
    numeric->addLargeAction(act);
    connect(act, &QAction::triggered, this, [this]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();

        QDialog dialog(this);
        dialog.setWindowTitle("参数长方体");
        QFormLayout layout(&dialog);
        const QStringList labels = {
            "起点 X（mm）", "起点 Y（mm）", "起点 Z（mm）",
            "长度 X（mm）", "宽度 Y（mm）", "高度 Z（mm）"
        };
        const double defaults[] = {0, 0, 0, 60, 40, 30};
        QVector<QDoubleSpinBox*> inputs;
        for (int i = 0; i < labels.size(); ++i) {
            QDoubleSpinBox* input = new QDoubleSpinBox(&dialog);
            input->setDecimals(4);
            input->setRange(i >= 3 ? 0.0001 : -1000000.0, 1000000.0);
            input->setValue(defaults[i]);
            layout.addRow(labels[i], input);
            inputs.append(input);
        }

        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        buttons.button(QDialogButtonBox::Ok)->setText("创建");
        buttons.button(QDialogButtonBox::Cancel)->setText("取消");
        layout.addRow(&buttons);
        connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        while (dialog.exec() == QDialog::Accepted) {
            try {
                const gp_Pnt origin(inputs[0]->value(), inputs[1]->value(), inputs[2]->value());
                const gp_Pnt opposite(origin.X() + inputs[3]->value(),
                                      origin.Y() + inputs[4]->value(),
                                      origin.Z() + inputs[5]->value());
                Handle(AIS_Shape) box = ModelMaker::make_box(origin, opposite);
                if (box.IsNull() || box->Shape().IsNull()) {
                    QMessageBox::warning(&dialog, "创建失败", "请检查长方体尺寸。");
                    continue;
                }
                occWidget->GetContext()->Display(box, true);
                m_displayedShapes.append(box);
                occWidget->GetView()->FitAll();
                entityInfo->setText(QString("长方体起点：(%1, %2, %3)\n长度：%4 mm\n宽度：%5 mm\n高度：%6 mm")
                    .arg(origin.X()).arg(origin.Y()).arg(origin.Z())
                    .arg(inputs[3]->value()).arg(inputs[4]->value()).arg(inputs[5]->value()));
                break;
            } catch (const Standard_Failure&) {
                QMessageBox::warning(&dialog, "创建失败", "无法生成长方体，请检查输入参数。");
            }
        }
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/cylinder.png"));
    act->setText("画圆柱体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawCylinderCommand* cmd = new DrawCylinderCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    act = new QAction(QIcon(":/icons/cylinder.png"), "参数圆柱", this);
    act->setActionGroup(group3D);
    numeric->addLargeAction(act);
    connect(act, &QAction::triggered, this, [this]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();

        QDialog dialog(this);
        dialog.setWindowTitle("参数圆柱");
        QFormLayout layout(&dialog);
        const QStringList labels = {
            "底面中心 X（mm）", "底面中心 Y（mm）", "底面中心 Z（mm）",
            "半径（mm）", "高度（mm）", "轴向 X", "轴向 Y", "轴向 Z"
        };
        const double defaults[] = {0, 0, 0, 10, 70, 0, 0, 1};
        QVector<QDoubleSpinBox*> inputs;
        for (int i = 0; i < labels.size(); ++i) {
            QDoubleSpinBox* input = new QDoubleSpinBox(&dialog);
            input->setDecimals(4);
            input->setRange(i == 3 || i == 4 ? 0.0001 : -1000000.0, 1000000.0);
            input->setValue(defaults[i]);
            layout.addRow(labels[i], input);
            inputs.append(input);
        }

        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        buttons.button(QDialogButtonBox::Ok)->setText("创建");
        buttons.button(QDialogButtonBox::Cancel)->setText("取消");
        layout.addRow(&buttons);
        connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        while (dialog.exec() == QDialog::Accepted) {
            const gp_Vec axis(inputs[5]->value(), inputs[6]->value(), inputs[7]->value());
            if (axis.Magnitude() <= Precision::Confusion()) {
                QMessageBox::warning(&dialog, "参数无效", "轴向向量不能为零，请重新输入。");
                continue;
            }
            try {
                const gp_Pnt center(inputs[0]->value(), inputs[1]->value(), inputs[2]->value());
                Handle(AIS_Shape) cylinder = ModelMaker::make_cylinder(
                    center, inputs[3]->value(), inputs[4]->value(), gp_Dir(axis));
                if (cylinder.IsNull() || cylinder->Shape().IsNull()) {
                    QMessageBox::warning(&dialog, "创建失败", "请检查圆柱尺寸。");
                    continue;
                }
                occWidget->GetContext()->Display(cylinder, true);
                m_displayedShapes.append(cylinder);
                occWidget->GetView()->FitAll();
                entityInfo->setText(QString("圆柱底面中心：(%1, %2, %3)\n半径：%4 mm\n高度：%5 mm\n轴向：(%6, %7, %8)")
                    .arg(center.X()).arg(center.Y()).arg(center.Z())
                    .arg(inputs[3]->value()).arg(inputs[4]->value())
                    .arg(inputs[5]->value()).arg(inputs[6]->value()).arg(inputs[7]->value()));
                break;
            } catch (const Standard_Failure&) {
                QMessageBox::warning(&dialog, "创建失败", "无法生成圆柱，请检查输入参数。");
            }
        }
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/cone.png"));
    act->setText("画圆锥体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawConeCommand* cmd = new DrawConeCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/sphere.png"));
    act->setText("画球体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawSphereCommand* cmd = new DrawSphereCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/torus.png"));
    act->setText("画圆环体");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DrawTorusCommand* cmd = new DrawTorusCommand(occWidget, this);
        connect(cmd, &DrawCommand::setDrawInfo, this, [=](QString info, Handle(AIS_Shape) anAIS){
            entityInfo->setText(info);
            m_displayedShapes.append(anAIS);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
        });
    });

    const QStringList shapeTitles = {"参数球", "参数圆锥／圆台", "参数圆环"};
    const QStringList shapeIcons = {":/icons/sphere.png", ":/icons/cone.png", ":/icons/torus.png"};
    for (int i = 0; i < shapeTitles.size(); ++i) {
        QAction* action = new QAction(QIcon(shapeIcons[i]), shapeTitles[i], this);
        action->setActionGroup(group3D);
        numeric->addLargeAction(action);
        connect(action, &QAction::triggered, this, [this, i]() { createNumericShape(i); });
    }
    const QStringList curveTitles = {"参数圆", "参数椭圆"};
    const QStringList curveIcons = {":/icons/circle.png", ":/icons/ellipse.png"};
    for (int i = 0; i < curveTitles.size(); ++i) {
        QAction* action = new QAction(QIcon(curveIcons[i]), curveTitles[i], this);
        action->setActionGroup(group3D);
        numeric->addLargeAction(action);
        connect(action, &QAction::triggered, this, [this, i]() { createNumericCurve(i); });
    }

    pannel = page->addPannel("");

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/model.png"));
    act->setText("自定义模型");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    connect(act,&QAction::triggered,this,[=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        TopoDS_Shape myDesignShape = MyCreation::MyDesign();
        Handle(AIS_Shape) anAisDesign = new AIS_Shape(myDesignShape);
        m_displayedShapes.append(anAisDesign);
        occWidget->GetContext()->Display(anAisDesign, true);
        occWidget->GetView()->FitAll();
    });
}

/* TODO: 完成设计按钮功能 */
void MainWindow::createCategoryDesign(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("曲线分析 · 实验参数");

    QAction* act = new QAction(this);
    act->setIcon(QIcon(":/icons/dispersion.png"));
    act->setText("离散");
    pannel->addLargeAction(act);
    /* Your code here */
    // 设置按钮功能
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        DispersionCommand* cmd = new DispersionCommand(occWidget, this);
        connect(cmd, &DesignCommand::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/poler.png"));
    act->setText("求极值");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        ExtremCommand* cmd = new ExtremCommand(occWidget, this);
        connect(cmd, &DesignCommand::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/project2curve.png"));
    act->setText("投影到线");
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        Project2CurveCommand* cmd = new Project2CurveCommand(occWidget, this);
        connect(cmd, &DesignCommand::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    SARibbonPannel* numericCurves = page->addPannel("曲线分析 · 自定义参数");
    QAction* sampling = new QAction(QIcon(":/icons/dispersion.png"), "自定义离散", this);
    numericCurves->addLargeAction(sampling);
    connect(sampling, &QAction::triggered, this, [this]() { applyNumericDesign(3); });

    pannel = page->addPannel("布尔与选择");

    act = new QAction(this);
    act->setText("交");
    act->setIcon(QIcon(":/icons/&.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        BoolDesignCommand* cmd = new BoolDesignCommand(1,occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setText("并");
    act->setIcon(QIcon(":/icons/U.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        BoolDesignCommand* cmd = new BoolDesignCommand(0,occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setText("差");
    act->setIcon(QIcon(":/icons/-.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        BoolDesignCommand* cmd = new BoolDesignCommand(2,occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);
    act->setIcon(QIcon(":/icons/transform.png"));
    act->setText("变换");
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    // 为所选择形体附着操控器，使得该形体能被手动缩放、旋转、平移
    // 若未选择形体，则取消操控器附着
    connect(act,&QAction::triggered,this,[=]() {
        // TransformCommand* cmd = new TransformCommand(occWidget, this);
        occWidget->stopActionHandler();
        occWidget->GetContext()->InitSelected();
        if(occWidget->GetContext()->HasSelectedShape()) {
            Handle(AIS_InteractiveObject) Current = occWidget->GetContext()->SelectedInteractive() ;
            occWidget->GetManipulator()->Attach(Current);
            occWidget->GetView()->Update();
        } else {
            occWidget->detachManipulator();
            occWidget->GetView()->Update();
        }
    });

    act = new QAction(this); // 先点击按钮，后选择元素
    act->setText("投影到面");
    act->setIcon(QIcon(":/icons/project2face.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        Project2FaceCommand* cmd = new Project2FaceCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    pannel = page->addPannel("圆角与倒角 · 实验参数");
    SARibbonPannel* numericFeatures = page->addPannel("圆角与倒角 · 自定义参数");

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("圆角");
    act->setIcon(QIcon(":/icons/fillet.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        FilletCommand* cmd = new FilletCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(QIcon(":/icons/fillet.png"), "自定义圆角", this);
    act->setActionGroup(group3D);
    numericFeatures->addLargeAction(act);
    connect(act, &QAction::triggered, this, [this]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        const auto context = occWidget->GetContext();
        context->InitSelected();
        if (context->NbSelected() != 1 || !context->HasSelectedShape() ||
            context->SelectedShape().ShapeType() != TopAbs_EDGE) {
            QMessageBox::information(this, "选择边", "请使用“选择边”模式选中一条边，再点击自定义圆角。");
            return;
        }
        Handle(AIS_Shape) source = Handle(AIS_Shape)::DownCast(context->SelectedInteractive());
        Handle(StdSelect_BRepOwner) owner = Handle(StdSelect_BRepOwner)::DownCast(context->SelectedOwner());
        if (source.IsNull() || owner.IsNull() || owner->Shape().IsNull() ||
            owner->Shape().ShapeType() != TopAbs_EDGE) {
            QMessageBox::warning(this, "选择无效", "无法获取所选边所属的模型。");
            return;
        }

        double radius = 4.0;
        while (true) {
            bool accepted = false;
            radius = QInputDialog::getDouble(this, "自定义圆角", "圆角半径（mm）", radius,
                                            0.0001, 1000000.0, 4, &accepted);
            if (!accepted) return;
            try {
                TopoDS_Shape shape = source->Shape();
                TopoDS_Edge edge = TopoDS::Edge(owner->Shape());
                if (source->HasTransformation()) {
                    BRepBuilderAPI_Transform placement(shape, source->Transformation(), true);
                    edge = TopoDS::Edge(placement.ModifiedShape(edge));
                    shape = placement.Shape();
                }
                Handle(AIS_Shape) result = AdvanceModeling::fillet(shape, edge, radius);
                if (result.IsNull()) {
                    QMessageBox::warning(this, "圆角失败", "该边无法生成此半径的圆角，请减小半径或取消后重新选边。");
                    continue;
                }
                if (source->HasColor()) {
                    Quantity_Color color;
                    source->Color(color);
                    result->SetColor(color);
                }
                context->ClearSelected(false);
                context->Erase(source, false);
                context->Display(result, true);
                m_displayedShapes.append(result);
                entityInfo->setText(QString("自定义圆角完成\n半径：%1 mm").arg(radius));
                break;
            } catch (const Standard_Failure&) {
                QMessageBox::warning(this, "圆角失败", "无法完成圆角，请调整半径或取消后重新选边。");
            }
        }
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("倒角");
    act->setIcon(QIcon(":/icons/corner.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        ChamferCommand* cmd = new ChamferCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(QIcon(":/icons/corner.png"), "自定义倒角", this);
    act->setActionGroup(group3D);
    numericFeatures->addLargeAction(act);
    connect(act, &QAction::triggered, this, [this]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        const auto context = occWidget->GetContext();
        context->InitSelected();
        if (context->NbSelected() != 1 || !context->HasSelectedShape() ||
            context->SelectedShape().ShapeType() != TopAbs_EDGE) {
            QMessageBox::information(this, "选择边", "请使用“选择边”模式选中一条边，再点击自定义倒角。");
            return;
        }
        Handle(AIS_Shape) source = Handle(AIS_Shape)::DownCast(context->SelectedInteractive());
        Handle(StdSelect_BRepOwner) owner = Handle(StdSelect_BRepOwner)::DownCast(context->SelectedOwner());
        if (source.IsNull() || owner.IsNull() || owner->Shape().IsNull() ||
            owner->Shape().ShapeType() != TopAbs_EDGE) {
            QMessageBox::warning(this, "选择无效", "无法获取所选边所属的模型。");
            return;
        }

        double distance = 4.0;
        while (true) {
            bool accepted = false;
            distance = QInputDialog::getDouble(this, "自定义倒角", "倒角距离（mm）", distance,
                                            0.0001, 1000000.0, 4, &accepted);
            if (!accepted) return;
            try {
                TopoDS_Shape shape = source->Shape();
                TopoDS_Edge edge = TopoDS::Edge(owner->Shape());
                if (source->HasTransformation()) {
                    BRepBuilderAPI_Transform placement(shape, source->Transformation(), true);
                    edge = TopoDS::Edge(placement.ModifiedShape(edge));
                    shape = placement.Shape();
                }
                Handle(AIS_Shape) result = AdvanceModeling::chamfer(shape, edge, distance);
                if (result.IsNull()) {
                    QMessageBox::warning(this, "倒角失败", "该边无法生成此距离的倒角，请减小距离或取消后重新选边。");
                    continue;
                }
                if (source->HasColor()) {
                    Quantity_Color color;
                    source->Color(color);
                    result->SetColor(color);
                }
                context->ClearSelected(false);
                context->Erase(source, false);
                context->Display(result, true);
                m_displayedShapes.append(result);
                entityInfo->setText(QString("自定义倒角完成\n距离：%1 mm").arg(distance));
                break;
            } catch (const Standard_Failure&) {
                QMessageBox::warning(this, "倒角失败", "无法完成倒角，请调整距离或取消后重新选边。");
            }
        }
    });

    pannel = page->addPannel("变换 · 实验参数");
    SARibbonPannel* numericTransforms = page->addPannel("变换 · 自定义参数");

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("移动");
    act->setIcon(QIcon(":/icons/translate.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        TranslateCommand* cmd = new TranslateCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(QIcon(":/icons/translate.png"), "数值平移", this);
    act->setActionGroup(group3D);
    numericTransforms->addLargeAction(act);
    connect(act, &QAction::triggered, this, [this]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        const auto context = occWidget->GetContext();
        context->InitSelected();
        if (context->NbSelected() != 1 || !context->HasSelectedShape()) {
            QMessageBox::information(this, "选择模型", "请先重置选择，再选择一个完整模型。");
            return;
        }
        Handle(AIS_Shape) source = Handle(AIS_Shape)::DownCast(context->SelectedInteractive());
        if (source.IsNull() || source->Shape().IsNull() ||
            !context->SelectedShape().IsPartner(source->Shape())) {
            QMessageBox::information(this, "选择模型", "请选择完整模型，而不是模型的边或面。");
            return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle("数值平移");
        QFormLayout layout(&dialog);
        const QStringList labels = {"X 位移（mm）", "Y 位移（mm）", "Z 位移（mm）"};
        QVector<QDoubleSpinBox*> inputs;
        for (const auto& label : labels) {
            QDoubleSpinBox* input = new QDoubleSpinBox(&dialog);
            input->setDecimals(4);
            input->setRange(-1000000.0, 1000000.0);
            layout.addRow(label, input);
            inputs.append(input);
        }
        QCheckBox copy("保留原件，生成副本", &dialog);
        layout.addRow(&copy);
        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        buttons.button(QDialogButtonBox::Ok)->setText("应用");
        buttons.button(QDialogButtonBox::Cancel)->setText("取消");
        layout.addRow(&buttons);
        connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        while (dialog.exec() == QDialog::Accepted) {
            const gp_Vec displacement(inputs[0]->value(), inputs[1]->value(), inputs[2]->value());
            if (displacement.Magnitude() <= Precision::Confusion()) {
                QMessageBox::information(&dialog, "参数无效", "位移不能全部为零。");
                continue;
            }
            try {
                TopoDS_Shape shape = source->Shape();
                if (source->HasTransformation())
                    shape = BRepBuilderAPI_Transform(shape, source->Transformation(), true).Shape();
                gp_Trsf translation;
                translation.SetTranslation(displacement);
                BRepBuilderAPI_Transform operation(shape, translation, true);
                if (!operation.IsDone() || operation.Shape().IsNull()) {
                    QMessageBox::warning(&dialog, "平移失败", "无法生成平移结果。");
                    continue;
                }
                context->ClearSelected(false);
                if (copy.isChecked()) {
                    Handle(AIS_Shape) result = new AIS_Shape(operation.Shape());
                    if (source->HasColor()) {
                        Quantity_Color color;
                        source->Color(color);
                        result->SetColor(color);
                    }
                    context->Display(result, true);
                    m_displayedShapes.append(result);
                } else {
                    source->ResetTransformation();
                    source->SetShape(operation.Shape());
                    context->Redisplay(source, true);
                }
                occWidget->GetView()->FitAll();
                entityInfo->setText(QString("平移完成\n位移：(%1, %2, %3) mm\n保留原件：%4")
                    .arg(displacement.X()).arg(displacement.Y()).arg(displacement.Z())
                    .arg(copy.isChecked() ? "是" : "否"));
                break;
            } catch (const Standard_Failure&) {
                QMessageBox::warning(&dialog, "平移失败", "无法完成平移，请检查所选模型和参数。");
            }
        }
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("旋转");
    act->setIcon(QIcon(":/icons/rotate.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        RotateCommand* cmd = new RotateCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("缩放");
    act->setIcon(QIcon(":/icons/scale.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        ScaleCommand* cmd = new ScaleCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("镜像");
    act->setIcon(QIcon(":/icons/mirror.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        MirrorCommand* cmd = new MirrorCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });

    act = new QAction(this);  // 先选择元素，后点击按钮
    act->setText("偏移");
    act->setIcon(QIcon(":/icons/offset.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */
    connect(act, &QAction::triggered, this, [=]() {
        occWidget->stopActionHandler();
        occWidget->detachManipulator();
        OffsetCommand* cmd = new OffsetCommand(occWidget, this);
        connect(cmd, &DesignCommand3D::setDesignInfo, this, [=](QString info){
            entityInfo->setText(info);
            QTimer::singleShot(0, this, [this]() { recordHistory(); });
            AIS_ListOfInteractive objects;
            occWidget->GetContext()->ObjectsInside(objects);
            for (AIS_ListIteratorOfListOfInteractive it(objects); it.More(); it.Next()) {
                Handle(AIS_Shape) shape = Handle(AIS_Shape)::DownCast(it.Value());
                if (!shape.IsNull() && !m_displayedShapes.contains(shape))
                    m_displayedShapes.append(shape);
            }
        });
    });
    const QStringList titles = {"自定义缩放", "自定义镜像", "自定义偏置"};
    const QStringList icons = {":/icons/scale.png", ":/icons/mirror.png", ":/icons/offset.png"};
    const int types[] = {0, 2, 1};
    for (int i = 0; i < titles.size(); ++i) {
        QAction* action = new QAction(QIcon(icons[i]), titles[i], this);
        action->setActionGroup(group3D);
        numericTransforms->addLargeAction(action);
        const int type = types[i];
        connect(action, &QAction::triggered, this, [this, type]() { applyNumericDesign(type); });
    }

}

/* TODO: 完成控制按钮功能 */
void MainWindow::createCategoryControl(SARibbonCategory *page)
{
    SARibbonPannel* pannel = page->addPannel("");

    QAction* act = new QAction(this);
    act->setText("开始仿真");
    act->setIcon(QIcon(":/icons/emulate.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */


    act = new QAction(this);
    act->setText("重置仿真");
    act->setIcon(QIcon(":/icons/reset.png"));
    act->setActionGroup(group3D);
    pannel->addLargeAction(act);
    /* Your code here */

}

void MainWindow::createCategoryView(SARibbonCategory *page)
{
}

void MainWindow::createCategoryHelp(SARibbonCategory *page)
{
}

void MainWindow::creatOperationDock(Robot* myRobot) {
QSlider asilder;
QPushButton botton;
QLabel label;
QLineEdit textEdit;
}

/* TODO: 导入模型 */
void MainWindow::on_importModel()
{
    QString modelFileName = QFileDialog::getOpenFileName(this,tr("选择模型文件"),"","*.step *.STEP *.stp *.STP\n"
                                                                                  "*.iges *.IGES *.igs *.IGS\n"
                                                                                  "*.stl *.STL\n"
                                                                                  "*.brep *.brp");
    if (modelFileName.isEmpty())
        return;

    Handle(AIS_InteractiveContext) context = occWidget->GetContext();
    TopoDS_Shape aShape;

    if (modelFileName.endsWith(".step") || modelFileName.endsWith(".STEP") ||
        modelFileName.endsWith(".stp") || modelFileName.endsWith(".STP"))
    {
        STEPControl_Reader aReader;
        if (aReader.ReadFile(modelFileName.toUtf8().constData()) == IFSelect_RetDone)
        {
            aReader.TransferRoots();
            aShape = aReader.OneShape();
        }
    }
    else if (modelFileName.endsWith(".iges") || modelFileName.endsWith(".IGES") ||
             modelFileName.endsWith(".igs") || modelFileName.endsWith(".IGS"))
    {
        IGESControl_Reader aReader;
        if (aReader.ReadFile(modelFileName.toUtf8().constData()) == IFSelect_RetDone)
        {
            aReader.TransferRoots();
            aShape = aReader.OneShape();
        }
    }
    else if (modelFileName.endsWith(".stl") || modelFileName.endsWith(".STL"))
    {
        StlAPI_Reader reader;
        if (!reader.Read(aShape, modelFileName.toUtf8().constData()))
        {
            QMessageBox::warning(this, tr("Error"), tr("Failed to load STL file."));
            return;
        }
    }
    else if (modelFileName.endsWith(".brep") || modelFileName.endsWith(".brp"))
    {
        BRep_Builder aBuilder;
        if (!BRepTools::Read(aShape, modelFileName.toUtf8().constData(), aBuilder))
        {
            QMessageBox::warning(this, tr("Error"), tr("Failed to load BREP file."));
            return;
        }
    }

    if (!aShape.IsNull())
    {
        Handle(AIS_Shape) aisShape = new AIS_Shape(aShape);
        context->Display(aisShape, Standard_True);
        context->SetCurrentObject(aisShape, true);
        m_displayedShapes.append(aisShape);
        occWidget->GetView()->FitAll();
        context->UpdateCurrentViewer();
    }
}

/* TODO: 导出模型 */
void MainWindow::on_exportModel()
{
    Handle(AIS_InteractiveContext) context = occWidget->GetContext();
    if (context.IsNull()) return;
    context->InitSelected();
    if (context->NbSelected() != 1 || !context->HasSelectedShape()) {
        QMessageBox::information(this, tr("提示"), tr("请选择一个需要导出的模型。"));
        return;
    }

    Handle(AIS_Shape) aisShape = Handle(AIS_Shape)::DownCast(context->SelectedInteractive());
    if (aisShape.IsNull() || aisShape->Shape().IsNull()) return;

    QString modelFileName = QFileDialog::getSaveFileName(this,tr("选择要保存的位置"),"","*.step *.STEP *.stp *.STP\n"
                                                                                "*.iges *.IGES *.igs *.IGS\n"
                                                                                "*.brep");
    if(modelFileName.isEmpty())
        return;

    try {
        TopoDS_Shape shapeToExport = aisShape->Shape();
        if (aisShape->HasTransformation()) {
            shapeToExport = BRepBuilderAPI_Transform(
                shapeToExport, aisShape->Transformation(), true).Shape();
        }
        const QByteArray path = modelFileName.toUtf8();
        bool written = false;
        if (modelFileName.endsWith(".step", Qt::CaseInsensitive) ||
        modelFileName.endsWith(".stp", Qt::CaseInsensitive))
        {
            STEPControl_Writer writer;
            if (writer.Transfer(shapeToExport, STEPControl_AsIs) == IFSelect_RetDone)
                written = writer.Write(path.constData()) == IFSelect_RetDone;
        }
        else if (modelFileName.endsWith(".iges", Qt::CaseInsensitive) ||
             modelFileName.endsWith(".igs", Qt::CaseInsensitive))
        {
            IGESControl_Writer writer;
            if (writer.AddShape(shapeToExport)) written = writer.Write(path.constData());
        }
        else if (modelFileName.endsWith(".brep", Qt::CaseInsensitive)) {
            written = BRepTools::Write(shapeToExport, path.constData());
        }
        if (!written)
            QMessageBox::warning(this, tr("导出失败"), tr("请检查模型、文件扩展名和保存路径。"));
    } catch (const Standard_Failure&) {
        QMessageBox::warning(this, tr("导出失败"), tr("模型转换失败，请检查所选模型。"));
    }
}

/* TODO: 导入机器人 */
void MainWindow::on_importRobot()
{
    QString fileName = QFileDialog::getOpenFileName(this,tr("选择机器人文件"),"","*.json");
    if(fileName.isEmpty())
        return;

    m_history.clear();
    m_historyIndex = -1;
    updateHistoryActions();
    // Remove Existing Robot
    if (myWorkRobot) {
        for (RobotLink* link : myWorkRobot->GetLinks()) {
            if (!link->RShape.IsNull())
                occWidget->GetContext()->Remove(link->RShape, Standard_False);
        }
        delete myWorkRobot;
        myWorkRobot = nullptr;
        occWidget->GetContext()->UpdateCurrentViewer();
    }

    // Create New Robot
    Robot* newrobot = new Robot();
    RobotCreator creator(fileName);
    creator.SetInput(newrobot);
    creator.run();

    QVector<RobotLink*> links = newrobot->GetLinks();
    if (links.size() != newrobot->GetDOF() + 1) {
        QMessageBox::warning(this, tr("错误"), tr("机器人 link 数量与 DOF 不匹配！"));
        delete newrobot;
        return;
    }

    // Display Robot
    for (RobotLink* link : links) {
        if (!link->RShape.IsNull())
            occWidget->GetContext()->Display(link->RShape, Standard_False);
    }

    myWorkRobot = newrobot;

    // Set Robot Position：用 JSON 里的初始 Posture 做一次正运动学
    QVector<double> position = myWorkRobot->GetNewPosture();
    if (!position.isEmpty())
        myWorkRobot->PerformFK(position);

    occWidget->GetView()->FitAll();
    occWidget->GetContext()->UpdateCurrentViewer();
}

/* TODO: 显示所有图形 */
void MainWindow::on_displayDelete()
{
    /* Your code here */
    // Display All
    const auto context = occWidget->GetContext();
    for (const auto& shape : m_displayedShapes) {
        if (!shape.IsNull()) context->Display(shape, false);
    }
    context->UpdateCurrentViewer();
}

/* TODO: 隐藏所选图形 */
void MainWindow::on_deleteSelected()
{
    /* Your code here */
    // Erase Selected
    occWidget->GetContext()->EraseSelected(true);
}

/* TODO: 设置颜色 */
void MainWindow::on_setItemColor()
{
    occWidget->GetContext()->InitSelected();
    if(occWidget->GetContext()->HasSelectedShape())
    {
        /* Your code here */

    }
    else
    {
        QMessageBox::critical(this,tr("错误"),tr("选择对象后再操作!"));
    }
}

/* TODO: 显示所选图形信息 */
void MainWindow::onShapeSelected()
{
    /* Your code here */
    // 获取AIS可交互环境
    const auto context = occWidget->GetContext();

    // 初始化已选形状
    context->InitSelected();

    // 获取已选择形状
    if (!context->MoreSelected() || !context->HasSelectedShape()) return;
    const TopoDS_Shape shape = context->SelectedShape();

    // 已选择形状为空
    if (shape.IsNull()) return;

    // 判断所选形状类型，在信息栏显示形状信息
    try {
        const QStringList types = {"组合体", "复合实体", "实体", "壳", "面", "线框", "边", "顶点", "形状"};
        QString info = QString("选中数量：%1\n类型：%2\n坐标：世界坐标系；长度单位：模型单位（课程模型按 mm）\n")
            .arg(context->NbSelected()).arg(types.value(int(shape.ShapeType()), "未知"));
        const auto pointText = [](const gp_Pnt& point) {
            return QString("(%1, %2, %3)")
                .arg(point.X(), 0, 'f', 4).arg(point.Y(), 0, 'f', 4).arg(point.Z(), 0, 'f', 4);
        };
        const auto directionText = [](const gp_Dir& direction) {
            return QString("(%1, %2, %3)")
                .arg(direction.X(), 0, 'f', 6).arg(direction.Y(), 0, 'f', 6).arg(direction.Z(), 0, 'f', 6);
        };

        Bnd_Box bounds;
        bounds.SetGap(0.0);
        BRepBndLib::AddOptimal(shape, bounds, false, false);
        if (!bounds.IsVoid() && !bounds.IsOpen()) {
            Standard_Real x1, y1, z1, x2, y2, z2;
            bounds.Get(x1, y1, z1, x2, y2, z2);
            info += QString("\n包围盒最小点：%1\n包围盒最大点：%2\nX 尺寸：%3\nY 尺寸：%4\nZ 尺寸：%5\n")
                .arg(pointText(gp_Pnt(x1, y1, z1))).arg(pointText(gp_Pnt(x2, y2, z2)))
                .arg(x2 - x1, 0, 'f', 4).arg(y2 - y1, 0, 'f', 4).arg(z2 - z1, 0, 'f', 4);
        }

        if (shape.ShapeType() == TopAbs_VERTEX) {
            info += "\n顶点坐标：" + pointText(BRep_Tool::Pnt(TopoDS::Vertex(shape)));
        } else if (shape.ShapeType() == TopAbs_EDGE) {
            BRepAdaptor_Curve curve(TopoDS::Edge(shape));
            if (curve.GetType() == GeomAbs_Circle) {
                const gp_Circ circle = curve.Circle();
                info += QString("\n圆／圆弧中心：%1\n半径：%2\n直径：%3\n法向：%4\n")
                    .arg(pointText(circle.Location())).arg(circle.Radius(), 0, 'f', 4)
                    .arg(2 * circle.Radius(), 0, 'f', 4).arg(directionText(circle.Axis().Direction()));
            } else if (curve.GetType() == GeomAbs_Line) {
                info += QString("\n直线边起点：%1\n直线边终点：%2\n")
                    .arg(pointText(curve.Value(curve.FirstParameter())))
                    .arg(pointText(curve.Value(curve.LastParameter())));
            } else {
                info += "\n该边不是解析直线或圆边，未推算半径。\n";
            }
        } else if (shape.ShapeType() == TopAbs_FACE) {
            BRepAdaptor_Surface surface(TopoDS::Face(shape));
            if (surface.GetType() == GeomAbs_Plane) {
                const gp_Pln plane = surface.Plane();
                gp_Dir normal = plane.Axis().Direction();
                if (shape.Orientation() == TopAbs_REVERSED) normal.Reverse();
                info += QString("\n平面参考点：%1\n面法向：%2\n")
                    .arg(pointText(plane.Location())).arg(directionText(normal));
            } else if (surface.GetType() == GeomAbs_Cylinder) {
                const gp_Cylinder cylinder = surface.Cylinder();
                info += QString("\n圆柱轴参考点：%1\n圆柱轴方向：%2\n半径：%3\n直径：%4\n")
                    .arg(pointText(cylinder.Location())).arg(directionText(cylinder.Axis().Direction()))
                    .arg(cylinder.Radius(), 0, 'f', 4).arg(2 * cylinder.Radius(), 0, 'f', 4);
            } else {
                info += "\n该面不是解析平面或圆柱面，未推算其几何参数。\n";
            }
        }
        TopTools_IndexedMapOfShape faces;
        TopExp::MapShapes(shape, TopAbs_FACE, faces);
        info += QString("\n不重复面数：%1\n").arg(faces.Extent());
        entityInfo->setPlainText(info);
    } catch (const Standard_Failure&) {
        entityInfo->setPlainText("无法读取所选形状的几何信息，请重新选择。");
    }

}
