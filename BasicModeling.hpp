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
#include <BRep_Tool.hxx>
#include <BRepClass_FaceClassifier.hxx>
#include <BRepTools.hxx>
#include <AIS_ListOfInteractive.hxx>
#include <Precision.hxx>
#include <limits>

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
        /* Your code here */
        if (shape.IsNull() || shape.ShapeType() != TopAbs_EDGE) return {};
        Standard_Real first, last;
        Handle(Geom_Curve) curve = BRep_Tool::Curve(TopoDS::Edge(shape), first, last);
        if (curve.IsNull()) return {};

        // 按学号末两位 16 等参数采样，包含两个端点。
        QVector<gp_Pnt> points;
        const int count = 16;
        for (int i = 0; i < count; ++i) {
            points.append(curve->Value(first + (last - first) * i / (count - 1)));
        }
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
        /* Your code here */
        if (shape1.IsNull() || shape2.IsNull() ||
            shape1.ShapeType() != TopAbs_EDGE || shape2.ShapeType() != TopAbs_EDGE) return {};
        Standard_Real first1, last1, first2, last2;
        Handle(Geom_Curve) curve1 = BRep_Tool::Curve(TopoDS::Edge(shape1), first1, last1);
        Handle(Geom_Curve) curve2 = BRep_Tool::Curve(TopoDS::Edge(shape2), first2, last2);
        if (curve1.IsNull() || curve2.IsNull()) return {};

        GeomAPI_ExtremaCurveCurve extrema(curve1, curve2, first1, last1, first2, last2);
        if (extrema.NbExtrema() == 0) return {};
        gp_Pnt max1, max2, min1, min2;
        Standard_Real maximum = -1.0;
        Standard_Real minimum = (std::numeric_limits<Standard_Real>::max)();
        // 按原要求比较算法返回的所有极值点对，不将采样近似当作极值。
        for (int i = 1; i <= extrema.NbExtrema(); ++i) {
            gp_Pnt p1, p2;
            extrema.Points(i, p1, p2);
            const Standard_Real distance = p1.SquareDistance(p2);
            if (distance > maximum) { maximum = distance; max1 = p1; max2 = p2; }
            if (distance < minimum) { minimum = distance; min1 = p1; min2 = p2; }
        }
        return {max1, max2, min1, min2};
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
        /* Your code here */
        if (shape1.IsNull() || shape2.IsNull()) return {};
        if (shape1.ShapeType() == TopAbs_EDGE && shape2.ShapeType() == TopAbs_VERTEX)
            return project2_curve(shape2, shape1);
        if (shape1.ShapeType() != TopAbs_VERTEX || shape2.ShapeType() != TopAbs_EDGE) return {};

        const gp_Pnt point = BRep_Tool::Pnt(TopoDS::Vertex(shape1));
        Standard_Real first, last;
        Handle(Geom_Curve) curve = BRep_Tool::Curve(TopoDS::Edge(shape2), first, last);
        if (curve.IsNull()) return {};
        GeomAPI_ProjectPointOnCurve projection(point, curve, first, last);
        if (projection.NbPoints() == 0) return {};
        return {point, projection.NearestPoint()};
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
        /* Your code here */
        if (shape1.IsNull() || shape2.IsNull()) return {};
        if (shape1.ShapeType() == TopAbs_FACE && shape2.ShapeType() == TopAbs_VERTEX)
            return project2_face(shape2, shape1);
        if (shape1.ShapeType() != TopAbs_VERTEX || shape2.ShapeType() != TopAbs_FACE) return {};

        const gp_Pnt point = BRep_Tool::Pnt(TopoDS::Vertex(shape1));
        const TopoDS_Face face = TopoDS::Face(shape2);
        Handle(Geom_Surface) surface = BRep_Tool::Surface(face);
        if (surface.IsNull()) return {};
        Standard_Real u1, u2, v1, v2;
        BRepTools::UVBounds(face, u1, u2, v1, v2);
        GeomAPI_ProjectPointOnSurf projection(point, surface, u1, u2, v1, v2);
        Standard_Real nearest = (std::numeric_limits<Standard_Real>::max)();
        gp_Pnt projected;
        bool found = false;
        // 排除落在裁剪面外或孔洞内的曲面投影。
        for (int i = 1; i <= projection.NbPoints(); ++i) {
            Standard_Real u, v;
            projection.Parameters(i, u, v);
            BRepClass_FaceClassifier classifier(face, gp_Pnt2d(u, v), Precision::Confusion());
            if (classifier.State() != TopAbs_IN && classifier.State() != TopAbs_ON) continue;
            const Standard_Real distance = point.SquareDistance(projection.Point(i));
            if (distance < nearest) {
                nearest = distance; projected = projection.Point(i); found = true;
            }
        }
        return found ? QVector<gp_Pnt>{point, projected} : QVector<gp_Pnt>{};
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
        if (context.IsNull() || selectionType < 0 || selectionType > 4) return;
        const TopAbs_ShapeEnum types[] = {
            TopAbs_SHAPE, TopAbs_VERTEX, TopAbs_EDGE, TopAbs_FACE, TopAbs_SOLID
        };
        context->Deactivate();
        AIS_ListOfInteractive displayed;
        context->DisplayedObjects(displayed);
        const int mode = selectionType == 0 ? 0 : AIS_Shape::SelectionMode(types[selectionType]);
        for (AIS_ListIteratorOfListOfInteractive it(displayed); it.More(); it.Next()) {
            if (!Handle(AIS_Shape)::DownCast(it.Value()).IsNull())
                context->Activate(it.Value(), mode);
        }
        context->UpdateCurrentViewer();
    }
    static QVector<gp_Pnt> disperse(TopoDS_Shape shape, int count)
    {
        if (shape.IsNull() || shape.ShapeType() != TopAbs_EDGE || count < 2) return {};
        Standard_Real first, last;
        Handle(Geom_Curve) curve = BRep_Tool::Curve(TopoDS::Edge(shape), first, last);
        if (curve.IsNull()) return {};
        QVector<gp_Pnt> points;
        // 闭合曲线不重复采样末端，保证指定数量的点分布在整条曲线上。
        const bool closed = curve->Value(first).Distance(curve->Value(last)) <= Precision::Confusion();
        const int intervals = closed ? count : count - 1;
        for (int i = 0; i < count; ++i)
            points.append(curve->Value(first + (last - first) * i / intervals));
        return points;
    }
};

#endif // BASICMODELING_H
