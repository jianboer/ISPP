#ifndef MODELMAKER_H
#define MODELMAKER_H

#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeTorus.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRep_Builder.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
#include <GC_MakeCircle.hxx>
#include <GC_MakeEllipse.hxx>
#include <GC_MakeSegment.hxx>
#include <gp_Circ.hxx>
#include <gp_Elips.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <TColgp_Array1OfPnt.hxx>
#include <TColStd_Array1OfReal.hxx>
#include <TColStd_Array1OfInteger.hxx>
#include <Standard_ConstructionError.hxx>
#include <AIS_Shape.hxx>
#include <Quantity_Color.hxx>

#include <QVector>

class ModelMaker
{
public:
    /*****************************************************
     * static Handle(AIS_Shape) make_point(gp_Pnt point)
     * 输入：非参数化点 point
     * 输出：一个可交互顶点，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画线段
     * ***************************************************/
    static Handle(AIS_Shape) make_point(gp_Pnt point)
    {
        const TopoDS_Shape shape = BRepBuilderAPI_MakeVertex(point).Shape();
        Handle(AIS_Shape) anAisPoint = new AIS_Shape(shape);
        return anAisPoint;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_line(gp_Pnt Pnt1, gp_Pnt Pnt2)
     * 输入：端点 Pnt1
     *      端点 Pnt2
     * 输出：一个可交互线段，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画线段
     * 1.取学号倒数第三位数字生成圆颜色：假设学号倒数第三位数字为3，则颜色为
     *   Quantity_Color(0.3, 0.3, 0.3, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_line(gp_Pnt Pnt1, gp_Pnt Pnt2)
    {
        const TopoDS_Shape shape = BRepBuilderAPI_MakeEdge(Pnt1, Pnt2).Shape();
        Handle(AIS_Shape) anAisLine = new AIS_Shape(shape);
        // 学号百位为 5，线段使用灰度 0.5。
        anAisLine->SetColor(Quantity_Color(0.5, 0.5, 0.5, Quantity_TOC_RGB));

        return anAisLine;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_circle(gp_Pnt p, Standard_Real r, Standard_Boolean is3D)
     * 输入：圆心点 p
     *      圆半径 r
     *      布尔值 is3D
     * 输出：一个可交互圆，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画圆
     * 1.判断是否是3D绘图，如果不是以世界坐标系z轴方向创建局部坐标系，在此坐标系中创建圆
     * 2.否则取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建圆，例：假设学号以123结尾，则坐标为（2, 1, 3）
     * 3.取学号倒数第二位数字生成圆颜色：假设学号倒数第二位数字为2，则颜色为
     *   Quantity_Color(0.2, 0.2, 0.2, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_circle(gp_Pnt p, Standard_Real r, Standard_Boolean is3D)
    {
        // 二维圆位于 XY 平面；三维圆的法向取学号的十位、百位、个位。
        const gp_Dir direction = is3D ? gp_Dir(1, 5, 6) : gp_Dir(0, 0, 1);
        const gp_Ax2 axis(p, direction);
        const gp_Circ circle(axis, r);

        const TopoDS_Shape shape = BRepBuilderAPI_MakeEdge(circle).Shape();
        Handle(AIS_Shape) anAisCircle = new AIS_Shape(shape);
        anAisCircle->SetColor(Quantity_Color(0.1, 0.1, 0.1, Quantity_TOC_RGB));

        return anAisCircle;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_elips(gp_Pnt p, Standard_Real r1, Standard_Boolean is3D)
     * 输入：椭圆中心点 p
     *      椭圆长半径 r1
     *      布尔值 is3D
     * 输出：一个可交互椭圆，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画椭圆
     * 1.取学号末位数字a计算椭圆短体半径 r2 = r1 / (a / 5.0 + 1.5)
     * 2.判断是否是3D绘图，如果不是以世界坐标系z轴方向创建局部坐标系，在此坐标系中创建椭圆
     * 3.取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建椭圆，例：假设学号以123结尾，则坐标为（2, 3, 1）
     * 4.取学号末尾位数字生成椭圆颜色：假设学号末尾位数字为3，则颜色为
     *   Quantity_Color(0.3, 0.3, 0.3, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_elips(gp_Pnt p, Standard_Real r1, Standard_Boolean is3D)
    {
        // 学号末位为 6，短半径按 r1 / (a / 5.0 + 1.5) 计算。
        const Standard_Real r2 = r1 / (6 / 5.0 + 1.5);
        const gp_Dir direction = is3D ? gp_Dir(1, 6, 5) : gp_Dir(0, 0, 1);
        const gp_Ax2 axis(p, direction);
        const gp_Elips ellipse(axis, r1, r2);

        const TopoDS_Shape shape = BRepBuilderAPI_MakeEdge(ellipse).Shape();
        Handle(AIS_Shape) anAisEllips = new AIS_Shape(shape);
        anAisEllips->SetColor(Quantity_Color(0.6, 0.6, 0.6, Quantity_TOC_RGB));

        return anAisEllips;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_BSpline(QVector<gp_Pnt> aPoints)
     * 输入：控制点数组 QVector<gp_Pnt> aPoints
     * 输出：一个可交互B样条，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画B样条曲线
     * 1.取学号末尾三位数字生成B样条颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.2, 0.1, 0.3, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_BSpline(QVector<gp_Pnt> aPoints)
    {
        const Standard_Integer poleCount = aPoints.size();
        if (poleCount < 2) {
            throw Standard_ConstructionError("A B-spline requires at least two control points.");
        }

        // 输入点直接作为控制极点；点数不足时相应降低曲线次数。
        const Standard_Integer degree = poleCount > 3 ? 3 : poleCount - 1;
        TColgp_Array1OfPnt poles(1, poleCount);
        for (Standard_Integer i = 1; i <= poleCount; ++i) {
            poles.SetValue(i, aPoints[i - 1]);
        }

        // 采用均匀节点和夹持端点，使曲线经过首尾控制点。
        const Standard_Integer knotCount = poleCount - degree + 1;
        TColStd_Array1OfReal knots(1, knotCount);
        TColStd_Array1OfInteger multiplicities(1, knotCount);
        for (Standard_Integer i = 1; i <= knotCount; ++i) {
            knots.SetValue(i, Standard_Real(i - 1) / (knotCount - 1));
            const bool isEndpoint = i == 1 || i == knotCount;
            multiplicities.SetValue(i, isEndpoint ? degree + 1 : 1);
        }

        Handle(Geom_BSplineCurve) curve =
            new Geom_BSplineCurve(poles, knots, multiplicities, degree);
        const TopoDS_Shape shape = BRepBuilderAPI_MakeEdge(curve).Shape();
        Handle(AIS_Shape) anAisSpline = new AIS_Shape(shape);
        anAisSpline->SetColor(Quantity_Color(0.1, 0.5, 0.6, Quantity_TOC_RGB));

        return anAisSpline;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_box(gp_Pnt Pnt1, gp_Pnt Pnt2)
     * 输入：长方体顶点 Pnt1
     *      Pnt1 对角顶点 Pnt2
     * 输出：一个可交互长方体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画长方体
     * 1.取学号末尾三位数字生成长方体颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.2, 0.3, 0.1, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_box(gp_Pnt Pnt1, gp_Pnt Pnt2)
    {
        const TopoDS_Shape shape = BRepPrimAPI_MakeBox(Pnt1, Pnt2).Shape();
        Handle(AIS_Shape) anAisBox = new AIS_Shape(shape);
        // RGB 分量依次取学号的十位、个位、百位，再除以 10。
        anAisBox->SetColor(Quantity_Color(0.1, 0.6, 0.5, Quantity_TOC_RGB));

        return anAisBox;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_cylinder(gp_Pnt p, Standard_Real H)
     * 输入：圆柱体地面中心点 p
     *      圆柱体高 H
     * 输出：一个可交互圆柱体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画圆柱体
     * 1.取学号末位数字a计算圆柱体地面半径 R = H / (a + 1.0)
     * 2.取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建圆柱体，例：假设学号以123结尾，则坐标为（3, 2, 1）
     * 3.取学号末尾三位数字生成圆柱体颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.3, 0.2, 0.1, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_cylinder(gp_Pnt p, Standard_Real H)
    {
        const Standard_Real R = H / (6 + 1.0);
        const gp_Ax2 axis(p, gp_Dir(6, 1, 5));

        const TopoDS_Shape shape = BRepPrimAPI_MakeCylinder(axis, R, H).Shape();
        Handle(AIS_Shape) anAisCylinder = new AIS_Shape(shape);
        anAisCylinder->SetColor(Quantity_Color(0.6, 0.1, 0.5, Quantity_TOC_RGB));

        return anAisCylinder;
    }

    // 数值建模入口，半径、高度和轴向独立于学号规则。
    static Handle(AIS_Shape) make_cylinder(
        gp_Pnt center, Standard_Real radius, Standard_Real height, gp_Dir direction)
    {
        const gp_Ax2 axis(center, direction);
        const TopoDS_Shape shape =
            BRepPrimAPI_MakeCylinder(axis, radius, height).Shape();
        Handle(AIS_Shape) cylinder = new AIS_Shape(shape);
        cylinder->SetColor(Quantity_Color(0.6, 0.1, 0.5, Quantity_TOC_RGB));
        return cylinder;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_cone(gp_Pnt p, Standard_Real R)
     * 输入：圆锥体地面中心点 p
     *      圆锥体地面半径 R
     * 输出：一个可交互圆锥体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画圆锥体
     * 1.取学号末位数字a计算圆锥体高度 H = R + a
     * 2.取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建圆锥体，例：假设学号以123结尾，则坐标为（3, 1, 2）
     * 3.取学号末尾三位数字生成圆锥体颜色，例：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.3, 0.1, 0.2, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_cone(gp_Pnt p, Standard_Real R)
    {
        const Standard_Real H = R + 6;
        const gp_Ax2 axis(p, gp_Dir(6, 5, 1));
        // 顶面半径为 0，得到完整圆锥。
        const TopoDS_Shape shape = BRepPrimAPI_MakeCone(axis, R, 0.0, H).Shape();
        Handle(AIS_Shape) anAisCone = new AIS_Shape(shape);
        anAisCone->SetColor(Quantity_Color(0.6, 0.5, 0.1, Quantity_TOC_RGB));

        return anAisCone;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_sphere(gp_Pnt center, Standard_Real R)
     * 输入：球体中心点 center
     *      球体半径 R
     * 输出：一个可交互球体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画球体
     * 1.取学号末尾三位数字生成球体颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.1, 0.3, 0.2, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_sphere(gp_Pnt center, Standard_Real R)
    {
        const TopoDS_Shape shape = BRepPrimAPI_MakeSphere(center, R).Shape();
        Handle(AIS_Shape) anAisSphere = new AIS_Shape(shape);
        anAisSphere->SetColor(Quantity_Color(0.5, 0.6, 0.1, Quantity_TOC_RGB));

        return anAisSphere;
    }

    /*****************************************************
     * static Handle(AIS_Shape) make_torus(gp_Pnt center, Standard_Real R1)
     * 输入：圆环体中心点 center
     *      圆环体中心环半径 R1
     * 输出：一个可交互圆环体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画圆环体
     * 1.取学号末位数字a计算圆环体截面半径 R2 = R1 / (a + 1.0)
     * 2.取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建圆环体，例：假设学号以123结尾，则坐标为（1, 2, 3）
     * 3.取学号末尾三位数字生成圆环体颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.1, 0.2, 0.3, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_torus(gp_Pnt center, Standard_Real R1)
    {
        const Standard_Real R2 = R1 / (6 + 1.0);
        const gp_Ax2 axis(center, gp_Dir(5, 1, 6));

        const TopoDS_Shape shape = BRepPrimAPI_MakeTorus(axis, R1, R2).Shape();
        Handle(AIS_Shape) anAisTorus = new AIS_Shape(shape);
        anAisTorus->SetColor(Quantity_Color(0.5, 0.1, 0.6, Quantity_TOC_RGB));

        return anAisTorus;
    }
    static Handle(AIS_Shape) make_cone(gp_Pnt center, Standard_Real bottomRadius,
        Standard_Real topRadius, Standard_Real height, gp_Dir direction)
    {
        const gp_Ax2 axis(center, direction);
        Handle(AIS_Shape) result = new AIS_Shape(
            BRepPrimAPI_MakeCone(axis, bottomRadius, topRadius, height).Shape());
        result->SetColor(Quantity_Color(0.6, 0.5, 0.1, Quantity_TOC_RGB));
        return result;
    }

    static Handle(AIS_Shape) make_torus(gp_Pnt center, Standard_Real majorRadius,
        Standard_Real minorRadius, gp_Dir direction)
    {
        Handle(AIS_Shape) result = new AIS_Shape(
            BRepPrimAPI_MakeTorus(gp_Ax2(center, direction), majorRadius, minorRadius).Shape());
        result->SetColor(Quantity_Color(0.5, 0.1, 0.6, Quantity_TOC_RGB));
        return result;
    }

    static Handle(AIS_Shape) make_circle(gp_Pnt center, Standard_Real radius, gp_Dir normal)
    {
        Handle(AIS_Shape) result = new AIS_Shape(
            BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(center, normal), radius)).Shape());
        result->SetColor(Quantity_Color(0.1, 0.1, 0.1, Quantity_TOC_RGB));
        return result;
    }

    static Handle(AIS_Shape) make_elips(gp_Pnt center, Standard_Real majorRadius,
        Standard_Real minorRadius, gp_Dir normal, gp_Dir majorDirection)
    {
        const gp_Ax2 axis(center, normal, majorDirection);
        Handle(AIS_Shape) result = new AIS_Shape(
            BRepBuilderAPI_MakeEdge(gp_Elips(axis, majorRadius, minorRadius)).Shape());
        result->SetColor(Quantity_Color(0.6, 0.6, 0.6, Quantity_TOC_RGB));
        return result;
    }
};

#endif // MODELMAKER_H
