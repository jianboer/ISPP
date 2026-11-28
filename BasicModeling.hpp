#ifndef BASICMODELING_H
#define BASICMODELING_H

#include "ModelMaker.hpp"
#include <TopoDS_Shape.hxx>
#include "TopoDS_Edge.hxx"
#include <TopoDS.hxx>
#include <GeomAPI_ExtremaCurveCurve.hxx>
#include <GeomAPI_ProjectPointOnCurve.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <AIS_InteractiveContext.hxx>
#include <QVector>

class BasicModeling
{
public:
    /*****************************************************x
     * QVector <gp_Pnt> disperse(TopoDS_Shape shape)
     * 输入：TopoDS_Shape shape 由曲线构成的拓扑边
     * 输出：QVector <gp_Pnt> 一组非参数化点
     *
     * TODO: 对曲线构成的拓扑边进行离散化。
     * 判断拓扑形状是否为边，并在拓扑边上均匀选取A个点，A为学号末两位数。
     * 通过参数化曲线获取边参数取值范围。根据所需取点个数A计算步长。
     * 依照步长依次获取曲线上的点并放入列表中。
     * ***************************************************/
    static QVector <gp_Pnt> disperse(TopoDS_Shape shape) {
        QVector <gp_Pnt> points;
        /* Your code here */

        return points;
    }

    /*****************************************************x
     * QVector <gp_Pnt> get_extrema(TopoDS_Shape shape1, TopoDS_Shape shape2)
     * 输入：TopoDS_Shape shape1 由曲线构成的拓扑边
     *      TopoDS_Shape shape2 由曲线构成的拓扑边
     * 输出：QVector <gp_Pnt> 一组非参数化点
     *
     * TODO: 计算两条拓扑边的最大极值点和最小极值点。
     * 判断两个拓扑形状的类型是否为边，并通过求极值算法计算所有极值点。
     * 极值点为一对点，两点间距离即两条边的最大或最小距离。
     * 从所有极值点找出最大极值点和最小极值点，分别放入列表中。
     * 列表0和1位存放最大极值点，列表2和3位存放最小极值点。
     * ***************************************************/
    static QVector <gp_Pnt> get_extrema(TopoDS_Shape shape1, TopoDS_Shape shape2) {
        QVector <gp_Pnt> points;
        /* Your code here */

        return points;
    }

    /*****************************************************x
     * QVector <gp_Pnt> project2_curve(TopoDS_Shape shape1, TopoDS_Shape shape2)
     * 输入：TopoDS_Shape shape1 拓扑点/边
     *      TopoDS_Shape shape2 拓扑边/点
     * 输出：QVector <gp_Pnt> 一组非参数化
     *
     * TODO: 计算拓扑点到拓扑边的投影。
     * 计算shape1到shape2的投影，或shape2到shape1的投影。
     * 取距离最近投影作为投影点，原始点和投影点分别存放在列表0和1位置。
     * 注意：shape1和shape2不一定是拓扑点或拓扑边，需要进行判断。
     *      若条件不满足不计算投影。
     * ***************************************************/
    static QVector <gp_Pnt> project2_curve(TopoDS_Shape shape1, TopoDS_Shape shape2) {
        QVector <gp_Pnt> points;
        /* Your code here */

        return points;
    }

    /*****************************************************x
     * QVector <gp_Pnt> project2_face(TopoDS_Shape shape1, TopoDS_Shape shape2)
     * 输入：TopoDS_Shape shape1 拓扑点/面
     *      TopoDS_Shape shape2 拓扑面/点
     * 输出：QVector <gp_Pnt> 一组非参数化
     *
     * TODO: 计算拓扑点到拓扑面的投影。
     * 计算shape1到shape2的投影，或shape2到shape1的投影。
     * 取距离最近投影作为投影点，原始点和投影点分别存放在列表0和1位置。
     * 注意：shape1和shape2不一定是拓扑点和拓扑面，需要进行判断。
     *      若条件不满足不计算投影。
     * ***************************************************/
    static QVector <gp_Pnt> project2_face(TopoDS_Shape shape1, TopoDS_Shape shape2) {
        QVector <gp_Pnt> points;
        /* Your code here */

        return points;
    }

    /*****************************************************x
     * void selection_activate(int selectionType, Handle(AIS_InteractiveContext) context)
     * 输入：int selectionType 模型选择类别
     *      Handle(AIS_InteractiveContext) context 一个AIS_InteractiveContext
     *
     * TODO: 针对所有可见模型切换选择模式。
     * 禁用所有已激活选择模式。
     * 根据输入的模型选择类别，选取对应拓扑类型枚举值，激活相应选择模式。
     * 模型选择类别数值参考MainWindow.cpp中重置选择、选择点、选择边、选择面、选择实体按钮代码。
     * ***************************************************/
    static void selection_activate(int selectionType, Handle(AIS_InteractiveContext) context) {
        /* Your code here */
    }
};

#endif // BASICMODELING_H
