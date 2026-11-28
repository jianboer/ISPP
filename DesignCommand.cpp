#include "DesignCommand.h"
#include "BasicModeling.hpp"
#include <Standard_Failure.hxx>


DesignCommand::DesignCommand(OccWidget *device, QObject *parent)
    : QObject{parent}
    , _device(device)
{
    /* TODO: Handle signals */
    /* Your code here */
    // 选中形状时，通过此获取选中的形状信息
    connect(_device, &OccWidget::selectShapeChanged, this, &DesignCommand::onDeviceItemSelected);
    // 获取取消设计信号
    connect(_device, &OccWidget::endAction, this, &DesignCommand::onDeviceCancel);
}

/*****************************************************x
 * void DispersionCommand::dealWithSelection()
 *
 * TODO: 曲线离散
 * 调用BasicModeling中离散功能函数获得离散点列表
 * ***************************************************/
void DispersionCommand::dealWithSelection()
{
    /* Your code here */
    // 获取AIS可交互环境
    // 初始化已选形状列表
    // 获取已选择形状列表
    // 已选择形状不唯一
    // 获得已选形状
    // 调用BasicModeling中离散功能函数获得离散点列表
    // 画出列表中的点
    // 发送setDesignInfo信号，在侧边栏中显示将曲线离散成多少个点的信息
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 1) { emit setDesignInfo("请选择一条边。 "); return; }
    try {
        const auto points = BasicModeling::disperse(selected[0]);
        if (points.isEmpty()) { emit setDesignInfo("请选择可离散的拓扑边。"); return; }
        for (const auto& point : points) {
            Handle(AIS_Shape) object = ModelMaker::make_point(point);
            context->Display(object, false);

        }
        context->UpdateCurrentViewer();
        emit setDesignInfo(QString("已将曲线按参数均匀离散成 %1 个点。").arg(points.size()));
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo("离散失败，请重新选择有效边。");
    }
}

/*****************************************************x
 * void ExtremCommand::dealWithSelection()
 *
 * TODO: 最大极值点
 * TODO: 最小极值点
 * 调用BasicModeling中极值功能函数获得极值点列表
 * 画出极值点以及极值线段，在侧边栏显示极值点坐标和极值线段长度
 * 若没有极值点，则在侧边栏显示"无法找到极值点，请重新选择图形"信息
 * ***************************************************/
void ExtremCommand::dealWithSelection()
{
    /* Your code here */
    // 获取AIS可交互环境
    // 初始化已选形状列表
    // 获取已选择形状列表
    // 已选择形状不唯二
    // 获得已选形状
    // 调用BasicModeling中求极值功能函数获得离散点列表
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 2) { emit setDesignInfo("请按住 Ctrl 选择两条边。"); return; }
    try {
        const auto points = BasicModeling::get_extrema(selected[0], selected[1]);
        if (points.size() != 4) {
            emit setDesignInfo("无法找到极值点，请重新选择图形"); return;
        }
        for (int i = 0; i < 4; i += 2) {
            QVector<Handle(AIS_Shape)> objects;
            objects.append(ModelMaker::make_point(points[i]));
            objects.append(ModelMaker::make_point(points[i + 1]));
            if (points[i].Distance(points[i + 1]) > Precision::Confusion())
                objects.append(ModelMaker::make_line(points[i], points[i + 1]));
            for (const auto& object : objects)
                object->SetColor(i == 0 ? Quantity_NOC_YELLOW : Quantity_NOC_GREEN);
            for (const auto& object : objects) {
                context->Display(object, false);
            }
        }
        context->UpdateCurrentViewer();
        emit setDesignInfo(QString("最大极值距离：%1\n点对：%2 → %3\n最小极值距离：%4\n点对：%5 → %6")
            .arg(points[0].Distance(points[1]))
            .arg(QString("(%1, %2, %3)").arg(points[0].X()).arg(points[0].Y()).arg(points[0].Z())).arg(QString("(%1, %2, %3)").arg(points[1].X()).arg(points[1].Y()).arg(points[1].Z()))
            .arg(points[2].Distance(points[3]))
            .arg(QString("(%1, %2, %3)").arg(points[2].X()).arg(points[2].Y()).arg(points[2].Z())).arg(QString("(%1, %2, %3)").arg(points[3].X()).arg(points[3].Y()).arg(points[3].Z())));
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo("无法找到极值点，请重新选择图形");
    }
}

/*****************************************************x
 * void Project2CurveCommand::dealWithSelection()
 *
 * TODO: 点到线投影
 * 调用BasicModeling中投影到线功能函数获得投影点列表
 * 画出投影点以及投影线段，在侧边栏显示投影点坐标和投影距离
 * 若没有投影点，则在侧边栏显示"无法投影，请重新选择图形"信息
 * ***************************************************/
void Project2CurveCommand::dealWithSelection()
{
    /* Your code here */
    const auto context = _device->GetContext();
    QVector<TopoDS_Shape> selected;
    for (context->InitSelected(); context->MoreSelected(); context->NextSelected()) {
        if (context->HasSelectedShape()) {
            const TopoDS_Shape shape = context->SelectedShape();
            if (!shape.IsNull()) selected.append(shape);
        }
    }
    if (selected.size() != 2) { emit setDesignInfo("请按住 Ctrl 选择一个点和一个目标形状。"); return; }
    try {
        const auto points = BasicModeling::project2_curve(selected[0], selected[1]);
        if (points.size() != 2) { emit setDesignInfo("无法投影，请重新选择图形"); return; }
        QVector<Handle(AIS_Shape)> objects;
        objects.append(ModelMaker::make_point(points[1]));
        if (points[0].Distance(points[1]) > Precision::Confusion())
            objects.append(ModelMaker::make_line(points[0], points[1]));
        for (const auto& object : objects) object->SetColor(Quantity_NOC_YELLOW);
        for (const auto& object : objects) {
            context->Display(object, false);
        }
        context->UpdateCurrentViewer();
        emit setDesignInfo(QString("原始点：%1\n投影点：%2\n投影距离：%3")
            .arg(QString("(%1, %2, %3)").arg(points[0].X()).arg(points[0].Y()).arg(points[0].Z())).arg(QString("(%1, %2, %3)").arg(points[1].X()).arg(points[1].Y()).arg(points[1].Z()))
            .arg(points[0].Distance(points[1])));
        disconnect(_device, nullptr, this, nullptr);
        deleteLater();
    } catch (const Standard_Failure&) {
        emit setDesignInfo("无法投影，请重新选择图形");
    }
}

void NotationCommand::dealWithSelection()
{

}
