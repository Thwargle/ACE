#include "Mods/ACEDungeonPath.h"
#include "Mods/ACEAutoQuest.h"
#include "ACEDatSubsystem.h"
#include "ACEClientSubsystem.h"
#include "Dat/ACELandblockMeshBuilder.h"
#include "Mods/ACEPluginTerrain.h"
#include "Algo/Reverse.h"

namespace ACEDungeonPath
{
// Half-metre samples in AC block-local coordinates. Multiple floors may share
// the same XY. Only physical room-to-room connections can join samples.
constexpr double Pitch=.5, Radius=.48, Step=.5, Height=1.85;
constexpr double JumpPenalty=8.;
constexpr int MinLandingSteps=3,MaxLandingSteps=6;
constexpr int MaxSamples=100000;

bool FPortalObstacle::Blocks(FVector From,FVector To) const
{
    // Clip to the vertical interval where the player's body could touch
    // this portal. A path on the floor above it is independent.
    const double Low=Base.Z-ACEDungeonPath::Height,High=Base.Z+Height;
    if(FMath::Min(From.Z,To.Z)>High||FMath::Max(From.Z,To.Z)<Low)return false;
    const FVector2D Start(From-Base),Delta(To-From);
    const double Dot=Start|Delta;
    // A portal may appear beside us, or we may just have exited one.
    // Permit departure from inside the margin, never a cut through it.
    if(From.Z>=Low&&From.Z<=High&&Start.SizeSquared()<=Clearance*Clearance&&Dot>=0.&&Delta.SizeSquared()>0.)return false;
    double T=Delta.SizeSquared()>0.?FMath::Clamp(-Dot/Delta.SizeSquared(),0.,1.):0.;
    if(To.Z!=From.Z)
    {
        const double A=(Low-From.Z)/(To.Z-From.Z),B=(High-From.Z)/(To.Z-From.Z);
        T=FMath::Clamp(T,FMath::Min(A,B),FMath::Max(A,B));
    }
    return (Start+Delta*T).SizeSquared()<=Clearance*Clearance;
}

bool FPortals::Blocks(FVector From,FVector To) const
{
    for(const auto& Portal:Obstacles)
        if((!Portal.Guid||Portal.Guid!=Destination)&&Portal.Blocks(From,To))return true;
    return false;
}

// Only these surveyed gaps permit jumps. Both ends must exist on
// unobstructed DAT floor samples. A wall is never a generic jump edge.
struct FJump {uint32 Block;FVector From,To;};
static const FJump Crossings[]={
    // Tower exterior, broken spiral stairs above the pressure plate, and
    // the open lip behind the final lever puzzle. All are one-way.
    {0x709d,{40.5,27,245.643},{42,32,246.745}},
    {0x644a,{19.5,-64,-21.361},{22.5,-64,-20.698}},
    {0x644a,{24,-62,-19.146},{24,-60,-17.95}},
    {0x644a,{18,-60,-17.95},{16,-60,-17.95}},
    {0x644a,{50,-61,-11.995},{50,-66,-12}},
    {0x1c6,{63,-10,0},{70,-10,0}},
    {0x1c6,{71,-10,0},{79,-10,0}},
    {0x1c6,{80,-33,0},{80,-40,0}},
    {0x1c6,{80,-40,0},{80,-50,0}},
    {0x1c6,{67,-60,0},{60,-66,0}},
    {0x1c6,{80,-10,0},{87,-10,0}},
    {0x1fd,{70,-90,-6},{77,-90,-6}},
    // Trothyr's Rest. Cross the center of the open shaft, clear of the
    // wall corners and the props on the sides of both ledges.
    {0x1fd,{76,-110,-18},{64,-110,-18}}
};
// LinkLandings only connects cardinal samples across a verified shaft.
// Preserve both ends on compression. A drop must exceed the steepest
// continuous walkable slope plus a step over this span. This also covers
// short broken stairs without mistaking an ordinary ramp for a jump.
static bool ExceedsWalkableDrop(double Span,double Down)
{
    constexpr double FloorZ=ACEPluginTerrain::WalkableZ;
    static const double MaxGrade=FMath::Sqrt(1./(FloorZ*FloorZ)-1.);
    return Down>Span*MaxGrade+Step+.001;
}
static bool LedgeDrop(FVector From,FVector To)
{
    const double Span=FVector::Dist2D(From,To);
    return Span>=MinLandingSteps*Pitch-.01&&Span<=MaxLandingSteps*Pitch+.01&&
        (FMath::IsNearlyEqual(From.X,To.X,.01)||FMath::IsNearlyEqual(From.Y,To.Y,.01))&&
        ExceedsWalkableDrop(Span,From.Z-To.Z);
}
bool JumpEdge(uint32 Cell,FVector From,FVector To)
{
    if(uint16(Cell)>=256&&LedgeDrop(From,To))return true;
    for(const auto& Jump:Crossings)
        if((Cell>>16)==Jump.Block&&From.Equals(Jump.From,.05)&&To.Equals(Jump.To,.05))return true;
    return false;
}

// Walk up to a shaft before charging. At a ramp's foot the lower sphere
// can still rest on the slope above the sampled floor.
constexpr double DropRadius=Radius*(1./ACEPluginTerrain::WalkableZ-1.)+.01;
double ApproachRadius(TConstArrayView<FVector> Gallery)
{
    return Gallery.Num()>=2&&LedgeDrop(Gallery[0],Gallery[1])?DropRadius:.45;
}

TOptional<FJumpInput> PlanJump(const UACEClientSubsystem& Client,FVector Position,FVector Takeoff,FVector Landing)
{
    const double Speed=Client.GetLocomotionSpeed(true);
    const FVector2D Travel(Landing-Position);
    const double Span=Travel.Size(),Rise=Landing.Z-Position.Z;
    if(Speed<=0.||Span<=0.||Client.GetMovementBurden()>=2.f)return {};
    // A deep shaft needs very little speed to reach the floor below. With
    // minimum charge the lower sphere can land back on the lip before it
    // clears the edge. Check progress along the outward normal at the
    // descending crossing of the takeoff plane, from the actual launch pose.
    const bool Drop=LedgeDrop(Takeoff,Landing);
    const FVector2D Out=FVector2D(Landing-Takeoff).GetSafeNormal();
    for(int Percent=1;Percent<=100;++Percent)
    {
        const double Charge=Percent*.01;
        const double Apex=Client.GetJumpHeight(Charge);
        if(Apex<=FMath::Max(0.,Rise))continue;
        const double Ascent=FMath::Sqrt(2.*Apex/9.8);
        const double Flight=Ascent+FMath::Sqrt(2.*(Apex-Rise)/9.8);
        const double Forward=Span/(Flight*Speed);
        if(Forward>.98)continue;
        if(Drop)
        {
            const double AboveLip=Apex+Position.Z-Takeoff.Z;
            if(AboveLip<=0.)continue;
            const double ClearTime=Ascent+FMath::Sqrt(2.*AboveLip/9.8);
            const auto Beyond=FVector2D(Position-Takeoff)+Travel*(ClearTime/Flight);
            if((Beyond|Out)<Radius)continue;
        }
        return FJumpInput{Charge,Forward};
    }
    return {};
}

struct FNode
{
    FVector P;
    uint32 Cell;
    int Next;
    int Links[8];
    int Prev=INDEX_NONE;
    double Cost=MAX_dbl;
    int Clearance=10;
    bool Blocked=false,Terrain=false;
    // A shaft uses a cardinal slot, but provides no floor beside this node.
    uint8 Drops=0;
    bool Walks(int D) const {return Links[D]>=0&&!(Drops&(1<<D));}
    FVector2f Grade=FVector2f::ZeroVector;
};

struct FGrid
{
    int SampleLimit=MaxSamples;
    TMap<FIntPoint,int> Columns;
    TArray<FNode> Nodes;
    struct FBarrier { FVector2D A,B; double Low,High,R; };
    TArray<FBarrier> Barriers;
    bool CheckOpenings=false;
    bool Valid=true;
    static constexpr int DX[]={1,0,-1,0,1,-1,-1,1},DY[]={0,1,0,-1,1,1,-1,-1};

    template<class F> void Scan(const FBox2D& Box,F Visit)
    {
        if(!Valid||Box.GetSize().GetMax()>128.){Valid=false;return;}
        const int X0=FMath::CeilToInt(Box.Min.X/Pitch),X1=FMath::FloorToInt(Box.Max.X/Pitch);
        const int Y0=FMath::CeilToInt(Box.Min.Y/Pitch),Y1=FMath::FloorToInt(Box.Max.Y/Pitch);
        for(int Y=Y0;Y<=Y1;++Y)for(int X=X0;X<=X1;++X)Visit(FIntPoint(X,Y),FVector2D(X*Pitch,Y*Pitch));
    }

    void Floor(uint32 Cell,FVector A,FVector B,FVector C)
    {
        const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        if(N.Z<ACEPluginTerrain::WalkableZ)return;
        FBox2D Box(ForceInit);
        Box+=FVector2D(A);Box+=FVector2D(B);Box+=FVector2D(C);
        Scan(Box.ExpandBy(.001),[&](FIntPoint XY,FVector2D P)
        {
            const FVector2D U(A),V(B),W(C);
            if(((V-U)^(P-U))<-.005||((W-V)^(P-V))<-.005||((U-W)^(P-W))<-.005)return;
            const double Z=A.Z-((P.X-A.X)*N.X+(P.Y-A.Y)*N.Y)/N.Z;
            int& Head=Columns.FindOrAdd(XY,INDEX_NONE);
            for(int I=Head;I>=0;I=Nodes[I].Next)if(FMath::Abs(Nodes[I].P.Z-Z)<.02)return;
            if(Nodes.Num()>=SampleLimit){Valid=false;return;}
            Head=Nodes.Add(FNode{FVector(P,Z),Cell,Head,{}});
            Nodes[Head].Grade=FVector2f(-N.X/N.Z,-N.Y/N.Z);
        });
    }

    // Stamp vertical spans only where they intersect a standing player.
    // A lintel, upper floor or low stair riser must not seal an opening.
    void Obstacle(FVector2D A,FVector2D B,double Low,double High,double Padding=0.)
    {
        const double R=Radius+Padding;
        if(CheckOpenings)Barriers.Add({A,B,Low,High,R});
        FBox2D Box(A,A);Box+=B;
        Scan(Box.ExpandBy(R),[&](FIntPoint XY,FVector2D P)
        {
            const int* Head=Columns.Find(XY);
            if(!Head)return;
            const FVector2D Hit(FMath::ClosestPointOnSegment(FVector(P,0),FVector(A,0),FVector(B,0)));
            const double DistSq=FVector2D::DistSquared(P,Hit);
            if(DistSq>R*R)return;
            for(int I=*Head;I>=0;I=Nodes[I].Next)
            {
                auto& S=Nodes[I];
                if(S.Blocked||High<=S.P.Z+Step+.01||Low>=S.P.Z+Height)continue;
                // Measure the last stair lip where the foot meets the slope.
                const double Rise=FMath::Clamp(double(FVector2D(S.Grade)|(Hit-P)),0.,Step);
                if(High<=S.P.Z+Step+Rise+.01)continue;
                // At an archway only the crown of the head reaches full
                // height. A square clearance box rejects walkable doorways.
                const double Cap=Low-(S.P.Z+Height-Radius);
                if(Cap>0&&DistSq>FMath::Square(Padding+FMath::Sqrt(FMath::Max(0.,Radius*Radius-Cap*Cap))))continue;
                S.Blocked=true;
            }
        });
    }

    void Face(uint32 Cell,const TArray<FVector>& V,bool Floors)
    {
        if(V.Num()<3)return;
        const FVector N=FVector::CrossProduct(V[1]-V[0],V[2]-V[0]).GetSafeNormal();
        if(Floors)
        {
            if(N.Z>=ACEPluginTerrain::WalkableZ)for(int I=2;I<V.Num();++I)Floor(Cell,V[0],V[I-1],V[I]);
            return;
        }
        if(N.Z>=ACEPluginTerrain::WalkableZ||N.IsNearlyZero())return;
        // Slice sloping wall edges at short intervals so a stairway doesn't
        // inherit the highest point of the entire wall along its length.
        double Low=V[0].Z,High=Low;
        for(const auto& P:V){Low=FMath::Min(Low,P.Z);High=FMath::Max(High,P.Z);}
        if(High-Low>128.){Valid=false;return;}
        // Short, sloping lintel faces need a finer vertical bound.
        const double SliceHeight=High-Low<1.25?.05:.25;
        for(double Z=Low;Z<=High;Z+=SliceHeight)
        {
            TArray<FVector2D,TInlineAllocator<8>> Slice;
            for(int I=0;I<V.Num();++I)
            {
                const auto A=V[I],B=V[(I+1)%V.Num()];
                if(A.Z>=Z&&A.Z<=Z+SliceHeight)Slice.Add(FVector2D(A));
                for(double Cut:{Z,Z+SliceHeight})if((A.Z<Cut&&B.Z>Cut)||(B.Z<Cut&&A.Z>Cut))
                    Slice.Add(FVector2D(FMath::Lerp(A,B,(Cut-A.Z)/(B.Z-A.Z))));
            }
            for(int I=1;I<Slice.Num();++I)Obstacle(Slice[0],Slice[I],Z,FMath::Min(Z+SliceHeight,High));
        }
    }

    // Only join surveyed takeoffs to their matching unobstructed landing.
    void LinkJumps(uint32 Block)
    {
        auto FloorAt=[&](FVector Point)->int
        {
            if(const auto* Head=Columns.Find(FIntPoint(FMath::RoundToInt(Point.X/Pitch),FMath::RoundToInt(Point.Y/Pitch))))
                for(int I=*Head;I>=0;I=Nodes[I].Next)
                    if(!Nodes[I].Blocked&&Nodes[I].P.Equals(Point,.05))return I;
            return INDEX_NONE;
        };
        for(const auto& Jump:Crossings)if(Jump.Block==Block)
        {
            const int From=FloorAt(Jump.From),To=FloorAt(Jump.To);
            if(From>=0&&To>=0)Jumps.Add(From,To);
        }
    }
    TMap<int,int> Jumps;

    // Never match a landing by XY through a ceiling or a closed wall.
    void LinkLandings(const TMap<uint32,FACEDatEnvCell>& Rooms)
    {
        for(auto& S:Nodes)if(!S.Blocked&&S.Clearance==1)
        {
            for(int D=0;D<4;++D)if(S.Links[D]<0&&S.Walks((D+2)%4))
            {
                const FIntPoint Origin(FMath::RoundToInt(S.P.X/Pitch),FMath::RoundToInt(S.P.Y/Pitch));
                int Landing=INDEX_NONE;
                for(int K=1;K<=MaxLandingSteps;++K)
                {
                    const auto* Head=Columns.Find(Origin+FIntPoint(DX[D]*K,DY[D]*K));
                    if(!Head)continue;
                    int Best=INDEX_NONE;
                    bool Stop=false;
                    for(int J=*Head;J>=0;J=Nodes[J].Next)
                    {
                        const auto& T=Nodes[J];
                        const double Down=S.P.Z-T.P.Z;
                        if(Down< -Height)continue;
                        // Link() already handled walkable steps. A floor just
                        // below a ramp edge is neither a walking connection
                        // nor an open shaft to the storey underneath it.
                        if(!ExceedsWalkableDrop(FMath::Max(MinLandingSteps,K)*Pitch,Down)){Stop=true;break;}
                        // New Hive's lower shaft is four storeys deep.
                        const double Limit=(S.Cell>>16)==0x28d&&S.P.Z>=-73.&&T.P.Z>=-96.1?24.1:12.1;
                        if(Down>Limit||T.Blocked||T.Clearance<2||K<MinLandingSteps||!T.Walks(D))continue;
                        // The middle of a ramp can be under the lip even
                        // when approached sideways. Require level footing
                        // for inferred landings. Link() handles ramp travel.
                        if(!T.Grade.IsNearlyZero(.01f))continue;
                        if(Best>=0&&Nodes[Best].P.Z>=T.P.Z)continue;
                        // Follow only the short, vertical chain of cells inside
                        // this shaft. No sideways hops into adjacent corridors.
                        TArray<uint32,TInlineAllocator<16>> Cells{S.Cell};
                        for(int I=0;I<Cells.Num()&&I<12&&!Cells.Contains(T.Cell);++I)
                        {
                            const auto* Room=Rooms.Find(Cells[I]);
                            if(!Room)continue;
                            for(auto& P:Room->CellPortals)
                            {
                                const auto Id=(S.Cell&0xffff0000u)|P.OtherCellId;
                                const auto* Next=Rooms.Find(Id);
                                if(Next&&!P.IsOutsidePortal()&&Next->Origin.Z<=Room->Origin.Z+.1&&
                                    FMath::Abs(Next->Origin.X-T.P.X)<=6.&&FMath::Abs(Next->Origin.Y-T.P.Y)<=6.)
                                    Cells.AddUnique(Id);
                            }
                        }
                        if(Cells.Contains(T.Cell))Best=J;
                    }
                    if(Stop)break;
                    if(Best<0)
                    {
                        if(Landing>=0)break;
                        continue;
                    }
                    // A short target deep below us needs a high arc to clear
                    // the lip. Prefer a little more travel on the same floor
                    // to avoid the lintel. Test each column as before, never
                    // extend over a hole, wall or change of floor.
                    if(Landing>=0&&(Nodes[Landing].Links[D]!=Best||
                        FMath::Abs(Nodes[Best].P.Z-Nodes[Landing].P.Z)>.01))break;
                    Landing=Best;
                    // Travel by the time we descend to launch height is the
                    // fraction 2 * ascent / flight of the horizontal span.
                    constexpr double MinApex=.35; // GetJumpHeight lower bound
                    const double FlightRatio=(1.+FMath::Sqrt(1.+(S.P.Z-Nodes[Best].P.Z)/MinApex))*.5;
                    if(K*Pitch+DropRadius>=(Radius+DropRadius)*FlightRatio)break;
                }
                if(Landing>=0){S.Links[D]=Landing;S.Drops|=1<<D;}
            }
        }
    }

    void Link(const TMap<uint32,FACEDatEnvCell>& Rooms,bool Bridges=false)
    {
        TArray<int> Queue;
        for(int I=0;I<Nodes.Num();++I)
        {
            auto& S=Nodes[I];
            if(S.Blocked)continue;
            const auto& Portals=Rooms.FindChecked(S.Cell).CellPortals;
            for(int D=0;D<8;++D)
            {
                S.Links[D]=INDEX_NONE;
                const FIntPoint XY(FMath::RoundToInt(S.P.X/Pitch)+DX[D],FMath::RoundToInt(S.P.Y/Pitch)+DY[D]);
                if(const auto* Head=Columns.Find(XY))for(int J=*Head;J>=0;J=Nodes[J].Next)
                {
                    const auto& T=Nodes[J];
                    // A continuous terrain slope is not a stair step. Half a
                    // metre horizontally can climb more than half a metre on
                    // a walkable triangle (especially on a diagonal).
                    constexpr double FloorZ=ACEPluginTerrain::WalkableZ;
                    const double Rise=S.Terrain&&T.Terrain?
                        Pitch*FMath::Sqrt((D<4?1.:2.)*(1./(FloorZ*FloorZ)-1.)):Step;
                    if(T.Blocked)continue;
                    if(FMath::Abs(S.P.Z-T.P.Z)>Rise+.001)
                    {
                        const auto& Low=S.P.Z<T.P.Z?S:T;
                        const auto& High=S.P.Z<T.P.Z?T:S;
                        const FVector2D Direction(High.P-Low.P);
                        // A ramp can begin between the last flat sample and
                        // the first inclined one. Test the riser at its foot.
                        double Uphill=FVector2D(Low.Grade)|Direction;
                        if(!High.Terrain&&Low.Grade.IsNearlyZero())
                            Uphill=FMath::Max(Uphill,FVector2D(High.Grade)|Direction);
                        if(Uphill<=0.||High.P.Z-Low.P.Z>Step+Uphill+.001)continue;
                    }
                    // A narrow entrance connector can fall between samples.
                    // Stairs can also be owned by the room under the landing.
                    if(T.Cell!=S.Cell&&!Portals.ContainsByPredicate([&](const auto& Door)
                    {
                        if(Door.OtherCellId==uint16(T.Cell))return true;
                        const auto* Middle=Rooms.Find((S.Cell&0xffff0000u)|Door.OtherCellId);
                        return Middle&&Middle->CellPortals.ContainsByPredicate([&](const auto& Exit)
                            {
                                if(Exit.OtherCellId==uint16(T.Cell))return true;
                                // A bridge deck can belong to the cells below it
                                // on BOTH ends. Require the two rooms above the
                                // samples to share a physical portal (Bellig).
                                if(!Bridges||Exit.IsOutsidePortal()||FMath::Abs(Middle->Origin.Z-S.P.Z)>.05)return false;
                                const auto* Deck=Rooms.Find((S.Cell&0xffff0000u)|Exit.OtherCellId);
                                return Deck&&FMath::Abs(Deck->Origin.Z-T.P.Z)<.05&&
                                    Deck->CellPortals.ContainsByPredicate([&](const auto& Dst)
                                        {return !Dst.IsOutsidePortal()&&Dst.OtherCellId==uint16(T.Cell);});
                            });
                    }))continue;
                    S.Links[D]=J;break;
                }
                if(S.Links[D]<0)S.Clearance=1;
            }
            if(S.Clearance==1)Queue.Add(I);
        }
        // Multi-source distance to walls, props and unsupported edges. Prefer
        // the middle of a passage, but retain tight paths when necessary.
        for(int I=0;I<Queue.Num();++I)
        {
            const auto& S=Nodes[Queue[I]];
            for(int J:S.Links)if(J>=0&&Nodes[J].Clearance>S.Clearance+1)
            {Nodes[J].Clearance=S.Clearance+1;Queue.Add(J);}
        }
    }

    // A narrow angled doorway can leave a single sample with zero cardinal
    // links. Require a straight passage through it, at the same elevation,
    // with actual clearance along both halves. Never cut a corner at a bend.
    bool ThroughOpening(const FNode& S,const FNode& T,int D) const
    {
        if(!CheckOpenings||S.Cell!=T.Cell||FMath::Abs(S.P.Z-T.P.Z)>.15)return false;
        auto Isolated=[](const FNode& N)
        {return N.Links[0]<0&&N.Links[1]<0&&N.Links[2]<0&&N.Links[3]<0;};
        const bool FromCentre=Isolated(S);
        if(!FromCentre&&!Isolated(T))return false;
        const auto& Centre=FromCentre?S:T;
        const auto& End=FromCentre?T:S;
        const int Opposite=4+(D-4+2)%4;
        const int Other=Centre.Links[FromCentre?Opposite:D];
        if(Other<0||Nodes[Other].Cell!=End.Cell||FMath::Abs(Nodes[Other].P.Z-Centre.P.Z)>.15)return false;
        // The side samples must be solid floor obstructed by the doorway.
        // Missing support or a drop either side is not a diagonal passage.
        const FIntPoint XY(FMath::RoundToInt(Centre.P.X/Pitch),FMath::RoundToInt(Centre.P.Y/Pitch));
        for(int Side=0;Side<4;++Side)
        {
            const auto* Column=Columns.Find(XY+FIntPoint(DX[Side],DY[Side]));
            bool Supported=false;
            for(int I=Column?*Column:INDEX_NONE;I>=0;I=Nodes[I].Next)
                if(Nodes[I].Cell==Centre.Cell&&Nodes[I].Blocked&&FMath::Abs(Nodes[I].P.Z-Centre.P.Z)<=Step)
                {Supported=true;break;}
            if(!Supported)return false;
        }
        const FVector A(FVector2D(End.P),0),B(FVector2D(Nodes[Other].P),0);
        const double Low=FMath::Min3(End.P.Z,Centre.P.Z,Nodes[Other].P.Z)+Step;
        const double High=FMath::Max3(End.P.Z,Centre.P.Z,Nodes[Other].P.Z)+Height;
        for(const auto& Wall:Barriers)
        {
            if(Wall.High<=Low||Wall.Low>=High)continue;
            const double Range=Wall.R+Pitch;
            if(FMath::Min(Wall.A.X,Wall.B.X)>Centre.P.X+Range||FMath::Max(Wall.A.X,Wall.B.X)<Centre.P.X-Range||
               FMath::Min(Wall.A.Y,Wall.B.Y)>Centre.P.Y+Range||FMath::Max(Wall.A.Y,Wall.B.Y)<Centre.P.Y-Range)continue;
            FVector X,Y;
            FMath::SegmentDistToSegmentSafe(A,B,FVector(Wall.A,0),FVector(Wall.B,0),X,Y);
            if(FVector::DistSquared(X,Y)<=FMath::Square(Wall.R))return false;
        }
        return true;
    }

    bool Solve(FVector From,FVector2D To,uint32 Goal,TArray<FVector>& Path,TOptional<double> TargetZ={},bool Overland=false,const FACEDatEnvCell* Contact=nullptr)
    {
        int Start=INDEX_NONE,End=INDEX_NONE;
        // A character pushed into the lip of a cliff may be standing on the
        // boundary of a non-walkable triangle. Escape on the same elevation.
        const double RadiusSq=Overland?FMath::Min(24.*24.,FVector2D::DistSquared(FVector2D(From),To)*.49):9.;
        double Near=Overland?4.:1.,Far=RadiusSq;
        for(int I=0;I<Nodes.Num();++I)
        {
            const auto& S=Nodes[I];if(S.Blocked)continue;
            const double A=FVector::DistSquared(S.P,From);
            if(A<Near&&FMath::Abs(S.P.Z-From.Z)<=Step+.05){Near=A;Start=I;}
            const double B=FVector2D::DistSquared(FVector2D(S.P),To);
            if(B<Far&&S.Cell==Goal&&(!TargetZ||FMath::Abs(S.P.Z-TargetZ.GetValue())<1.5)){Far=B;End=I;}
        }
        if(Start<0||End<0)return false;
        struct FVisit{int Id;double Cost,Estimate;bool operator<(const FVisit& Other)const{return Estimate<Other.Estimate;}};
        TArray<FVisit> Open;
        Nodes[Start].Cost=0;
        Open.HeapPush(FVisit{Start,0,0});
        while(!Open.IsEmpty())
        {
            FVisit V;Open.HeapPop(V,EAllowShrinking::No);
            const auto& S=Nodes[V.Id];
            if(V.Cost>S.Cost)continue;
            if(V.Id==End)break;
            if(!Jumps.IsEmpty())if(const int* Id=Jumps.Find(V.Id))
            {
                auto& T=Nodes[*Id];
                const double Cost=S.Cost+FVector::Distance(S.P,T.P)+JumpPenalty;
                if(Cost<T.Cost)
                {
                    T.Cost=Cost;T.Prev=V.Id;
                    Open.HeapPush(FVisit{*Id,Cost,Cost+FVector::Distance(T.P,Nodes[End].P)});
                }
            }
            for(int D=0;D<8;++D)
            {
                const int J=S.Links[D];if(J<0)continue;
                if(D>=4&&(!S.Walks(D-4)||!S.Walks((D-3)%4))&&!ThroughOpening(S,Nodes[J],D))continue;
                auto& T=Nodes[J];
                // Only a shaft link skips adjacent grid samples. Prefer a
                // nearby walk down the ramp, especially for tight landings.
                const bool Drop=(S.Drops&(1<<D))!=0;
                const double Travel=FVector::Distance(S.P,T.P)+(Drop?JumpPenalty:0.);
                const double Cost=S.Cost+Travel*(1.+4./(T.Clearance*T.Clearance));
                if(Cost>=T.Cost)continue;
                T.Cost=Cost;T.Prev=V.Id;
                Open.HeapPush(FVisit{J,Cost,Cost+FVector::Distance(T.P,Nodes[End].P)});
            }
        }
        if(Nodes[End].Cost==MAX_dbl)
        {
            // A portal can have a solid plinth or an enclosed centre. Use
            // only a reachable approach on the same floor in its own cell.
            End=INDEX_NONE;Far=RadiusSq;
            for(int I=0;I<Nodes.Num();++I)
            {
                const auto& S=Nodes[I];
                if(S.Cell!=Goal||S.Cost==MAX_dbl||(TargetZ&&FMath::Abs(S.P.Z-TargetZ.GetValue())>=1.5))continue;
                const double D=FVector2D::DistSquared(FVector2D(S.P),To);
                if(D<Far){Far=D;End=I;}
            }
            // A prisoner can speak through bars in a room opening. Only for
            // an NPC, allow a reachable sample on the other side of that
            // opening, within talking distance and on the same floor.
            if(End==INDEX_NONE&&Contact&&TargetZ)
            {
                Far=4.;
                for(int I=0;I<Nodes.Num();++I)
                {
                    const auto& S=Nodes[I];
                    if(S.Cost==MAX_dbl||FMath::Abs(S.P.Z-*TargetZ)>.8)continue;
                    const double D=FVector2D::DistSquared(FVector2D(S.P),To);
                    if(D>=Far)continue;
                    if(Contact->CellPortals.ContainsByPredicate([&](const auto& Door)
                        {return !Door.IsOutsidePortal()&&Door.OtherCellId==uint16(S.Cell);}))
                    {Far=D;End=I;}
                }
            }
            if(End==INDEX_NONE)return false;
        }
        // Collapse straight runs only. Keep every bend and change of grade
        // checked by the search, including the approach to the final doorway.
        for(int At=End;At!=Start;At=Nodes[At].Prev)
        {
            const auto P=Nodes[At].P;
            if((!Jumps.IsEmpty()&&Jumps.FindRef(Nodes[At].Prev,INDEX_NONE)==At)||
                LedgeDrop(Nodes[Nodes[At].Prev].P,P))
            {
                // Adjacent jumps share an endpoint. Each consumes its own pair.
                Path.Add(P);
                Path.Add(Nodes[Nodes[At].Prev].P);continue;
            }
            if(!Path.IsEmpty()&&Path.Last()==P)continue;
            if(Path.IsEmpty()||!(Path.Last()-P).GetSafeNormal().Equals((P-Nodes[Nodes[At].Prev].P).GetSafeNormal(),.01))Path.Add(P);
        }
        Algo::Reverse(Path);
        // Eight-direction searches can alternate short diagonals with
        // straight steps on an otherwise empty hillside. Skip those bends
        // only on clear terrain with room to steer, never at a doorway.
        if(Overland&&Path.Num()>1)
        {
            auto Clear=[&](FVector A,FVector B)
            {
                const int Count=FMath::CeilToInt(FVector::Distance(A,B)/(Pitch*.5));
                for(int I=0;I<=Count;++I)
                {
                    const auto P=FMath::Lerp(A,B,double(I)/FMath::Max(1,Count));
                    const auto* Head=Columns.Find(FIntPoint(FMath::RoundToInt(P.X/Pitch),FMath::RoundToInt(P.Y/Pitch)));
                    if(!Head)return false;
                    const auto& S=Nodes[*Head];
                    if(!S.Terrain||S.Blocked||S.Clearance<3||FMath::Abs(P.Z-S.P.Z)>.55)return false;
                }
                return true;
            };
            FVector Anchor=From;
            int Write=0;
            for(int I=0;I<Path.Num();++I)
            {
                if(I+1<Path.Num()&&Clear(Anchor,Path[I+1]))continue;
                Anchor=Path[I];Path[Write++]=Anchor;
            }
            Path.SetNum(Write,EAllowShrinking::No);
        }
        return true;
    }
};

template<class T,class F> static void Faces(FGrid& Grid,const T& Geometry,uint32 Id,bool Floors,F Transform)
{
    TArray<FVector> V;
    for(uint16 Index:Geometry.PhysicsCollisionPolyIds)
    {
        const auto* Face=Geometry.PhysicsPolygons.Find(Index);if(!Face)continue;
        V.Reset();
        for(auto Vertex:Face->VertexIds)
            if(const auto* P=Geometry.Vertices.Find(uint16(Vertex)))V.Add(Transform(P->Origin));
        if(V.Num()==Face->VertexIds.Num())Grid.Face(Id,V,Floors);
    }
}

struct FRoomReader
{
    UACEDatSubsystem* Dat;
    TMap<uint32,FACEDatEnvironment> Environments;
    TMap<uint32,FACEDatGfxObj> Models;
    TMap<uint32,FACEDatSetupModel> Setups;
    explicit FRoomReader(UACEDatSubsystem* In):Dat(In){}

    template<class T> const T* Read(uint32 Id,TMap<uint32,T>& Cache,bool(*Parse)(FACEDatCursor&,T&))
    {
        if(auto* Cached=Cache.Find(Id))return Cached;
        TArray<uint8> Blob;
        if(!Dat->GetPortalDat()->ReadFile(Id,Blob))return nullptr;
        FACEDatCursor Cursor(Blob);
        T Value;
        return Parse(Cursor,Value)?&Cache.Add(Id,MoveTemp(Value)):nullptr;
    }

    const FACEDatCellStruct* Structure(const FACEDatEnvCell& Room)
    {
        auto* Env=Read(Room.EnvironmentId,Environments,ACEDatUnpack::UnpackEnvironment);
        return Env?Env->Cells.Find(Room.CellStructure):nullptr;
    }

    template<class F> static void Obstacles(FGrid& Grid,const TArray<FACEDatCollisionShape>& Shapes,
        F World,double Scale=1.,double Margin=0.)
    {
        for(const auto& Shape:Shapes)
        {
            const FVector C=World(Shape.Origin);
            const double R=Scale*Shape.Radius;
            const double Bottom=Shape.Height>0?C.Z:C.Z-R;
            const double Top=C.Z+(Shape.Height>0?Scale*Shape.Height:R);
            Grid.Obstacle(FVector2D(C),FVector2D(C),Bottom,Top,R+Margin);
        }
    }

    template<class F> void Hull(FGrid& Grid,uint32 Model,uint32 Id,bool Floors,F World)
    {
        const auto* Setup=Read(Model,Setups,ACEDatUnpack::UnpackSetupModel);
        if(!Setup)return;
        for(int I=0;I<Setup->Parts.Num();++I)
        {
            const auto* Part=Read(Setup->Parts[I],Models,ACEDatUnpack::UnpackGfxObj);
            if(!Part)continue;
            Faces(Grid,*Part,Id,Floors,[&](FVector3f V)
            {
                if(Setup->DefaultScale.IsValidIndex(I))V*=Setup->DefaultScale[I];
                if(Setup->DefaultPlacementFrames.IsValidIndex(I))V=Setup->DefaultPlacementFrames[I].TransformPosition(V);
                return World(V);
            });
        }
    }

    void Props(FGrid& Grid,const FACEDatEnvCell& Room,uint32 Id,bool Floors)
    {
        for(const auto& Obj:Room.StaticObjects)
        {
            auto World=[&](FVector3f V){return FVector(Obj.Orientation.RotateVector(V)+Obj.Origin);};
            if((Obj.Id>>24)==1)
            {
                if(auto* Gfx=Read(Obj.Id,Models,ACEDatUnpack::UnpackGfxObj))Faces(Grid,*Gfx,Id,Floors,World);
                continue;
            }
            if((Obj.Id>>24)!=2)continue;
            TArray<FACEDatCollisionShape> Shapes;bool BSP=false;
            if(!Dat->GetSetupCollisionShapes(Obj.Id,Shapes,BSP))continue;
            if(!Floors)Obstacles(Grid,Shapes,World);
            if(BSP)Hull(Grid,Obj.Id,Id,Floors,World);
        }
    }
};

bool Find(UACEDatSubsystem* Dat,uint32 Start,FVector From,uint32 Goal,FVector2D To,TArray<FVector>& Path,bool AllowDescent,TOptional<double> ContactZ)
{
    Path.Reset();
    if(!Dat||!Dat->IsCellReady()||!Dat->GetPortalDat()||uint16(Start)<256||uint16(Goal)<256||
        (Start>>16)!=(Goal>>16)||From.ContainsNaN()||To.ContainsNaN())return false;
    FRoomReader Reader(Dat);
    TMap<uint32,uint32> Parent;
    TMap<uint32,FACEDatEnvCell> Rooms;
    TArray<uint32> Queue{Start};Parent.Add(Start,Start);
    const uint32 Block=Start&0xffff0000u;
    // Include vertical connections here. A ramp may be a static setup
    // attached to the lower cell. Only sampled physical floors can make
    // those connections traversable in the detailed search below.
    // The Ancient Caves and Dark Spiral have more than 1,024 cells.
    // Keep detailed floor sampling limited to the corridor below.
    const int CellLimit=AllowDescent?4096:1024;
    for(int I=0;I<Queue.Num()&&I<CellLimit;++I)
    {
        const uint32 Id=Queue[I];
        auto& Room=Rooms.Add(Id);
        if(!Dat->LoadEnvCell(Id,Room))continue;
        if(Id==Goal)break;
        for(const auto& Door:Room.CellPortals)
        {
            const auto Next=Block|Door.OtherCellId;
            if(Door.IsOutsidePortal()||Door.OtherCellId<256||Parent.Contains(Next))continue;
            Parent.Add(Next,Id);Queue.Add(Next);
        }
    }
    if(!Rooms.Contains(Goal))return false;
    TArray<uint32> Region;
    for(uint32 At=Goal;;At=Parent.FindChecked(At))
    {
        Region.AddUnique(At);
        for(const auto& Door:Rooms.FindChecked(At).CellPortals)
            if(!Door.IsOutsidePortal()&&Door.OtherCellId>=256)Region.AddUnique(Block|Door.OtherCellId);
        if(At==Start)break;
    }
    auto Search=[&]()
    {
        FGrid Grid;
        if(AllowDescent)Grid.SampleLimit=MaxSamples*3;
        for(bool Floors:{true,false})for(uint32 Id:Region)
        {
            if(!Grid.Valid)return false;
            if(!Rooms.Contains(Id))Dat->LoadEnvCell(Id,Rooms.Add(Id));
            const auto& Room=Rooms.FindChecked(Id);
            const auto* Shape=Reader.Structure(Room);if(!Shape)continue;
            Faces(Grid,*Shape,Id,Floors,[&](FVector3f V){return FVector(Room.Orientation.RotateVector(V)+Room.Origin);});
            Reader.Props(Grid,Room,Id,Floors);
        }
        if(!Grid.Valid)return false;
        // Exclude only thresholds marked by the installed quest package.
        // A locked shortcut may connect otherwise walkable floor cells.
        for(const FVector& Door:ACEAutoQuest::AvoidDoors(Block>>16))
            for(auto& Node:Grid.Nodes)
                if(FVector::DistSquared(Node.P,Door)<4.)Node.Blocked=true;
        Grid.Link(Rooms,AllowDescent);
        if(AllowDescent)Grid.LinkLandings(Rooms);
        Grid.LinkJumps(Block>>16);
        return Grid.Solve(From,To,Goal,Path,ContactZ,false,ContactZ?Rooms.Find(Goal):nullptr);
    };
    if(Search())return true;
    // The shortest cell chain can lead straight across an open atrium.
    // Look for a detour via nearby stairwells without permitting a drop.
    const int Original=Region.Num();
    int First=0;
    for(int Ring=0;Ring<8&&Region.Num()<512;++Ring)
    {
        const int Last=Region.Num();
        for(int I=First;I<Last;++I)
        {
            const uint32 Id=Region[I];
            if(!Rooms.Contains(Id))Dat->LoadEnvCell(Id,Rooms.Add(Id));
            for(const auto& Door:Rooms.FindChecked(Id).CellPortals)
                if(!Door.IsOutsidePortal()&&Door.OtherCellId>=256)Region.AddUnique(Block|Door.OtherCellId);
        }
        if(Last==Region.Num())break;
        First=Last;
    }
    if(Region.Num()>Original&&Search())return true;
    if(!AllowDescent)return false;
    // Some portal destinations reference a neighbouring room. The live
    // position may be in an adjoining wing outside the shortest cell chain.
    const auto Info=Dat->GetLandblockInfo(Block);
    if(!Info||Info->NumCells>1024)return false;
    Region.Reset();
    for(uint32 I=0;I<Info->NumCells;++I)Region.Add(Block|(0x100+I));
    return Search();
}

static bool TerrainSample(UACEDatSubsystem* Dat,uint32 Cell,FVector2D P,float& HeightAc)
{
    const int DX=FMath::FloorToInt(P.X/192.),DY=FMath::FloorToInt(P.Y/192.);
    const int X=int(Cell>>24)+DX,Y=int((Cell>>16)&255)+DY;
    if(X<0||X>255||Y<0||Y>255)return false;
    const auto* Mesh=Dat->FindLandblockMesh((uint32(X)<<24)|(uint32(Y)<<16));
    FVector N;
    return Mesh&&Mesh->BlockWaterType!=2&&FACELandblockMeshBuilder::SampleHeightAc(
        *Mesh,P.X-192.*DX,P.Y-192.*DY,HeightAc,&N)&&N.Z>=ACEPluginTerrain::WalkableZ;
}

// At a landcell vertex two walkable triangles may share only a point.
// Leave steering room around such corners. Taper the
// clearance at the start so a player already on an edge can back out.
static bool CornerClear(UACEDatSubsystem* Dat,uint32 Cell,FVector2D From,FVector2D P)
{
    constexpr double Margin=Radius+Pitch;
    if(FMath::Abs(P.X-FMath::GridSnap(P.X,24.))>3.*Margin ||
       FMath::Abs(P.Y-FMath::GridSnap(P.Y,24.))>3.*Margin)return true;
    const double D=FMath::Min(Margin,FVector2D::Distance(P,From)*.5);
    float H;
    for(FVector2D Offset:{FVector2D(D,0),FVector2D(-D,0),FVector2D(0,D),FVector2D(0,-D)})
        if(!TerrainSample(Dat,Cell,P+Offset,H))return false;
    return true;
}

// A plateau can require walking away from the goal for more than the
// detailed search margin. Look ahead over resident landblocks, then let
// the half-metre search check walls and props along the next section.
static FVector2D TerrainAim(UACEDatSubsystem* Dat,uint32 Cell,FVector2D From,FVector2D To,TOptional<FVector2D> Objective)
{
    constexpr int Limit=60,Side=2*Limit+1,Center=Side*Limit+Limit;
    constexpr double Spacing=4.;
    auto Sample=[&](FVector2D P,float& HeightAc)
    {
        return TerrainSample(Dat,Cell,P,HeightAc);
    };
    const auto Goal=From+(Objective.Get(To)-From).GetClampedToMaxSize(176.);
    const double Length=FVector2D::Distance(From,Goal);
    if(Length<12.)return To;
    const auto Direction=(Goal-From)/Length;
    bool Clear=true;
    for(double D=2.;D<Length;D+=2.)
    {
        float H;
        const auto P=From+Direction*D;
        if(!Sample(P,H)||!CornerClear(Dat,Cell,From,P)){Clear=false;break;}
    }
    float FirstHeight;
    if(Clear&&Sample(From+Direction*(Pitch*.5),FirstHeight))return To;
    // The local walking segment can end just short of a ridge. Compare
    // passes against the real destination. Projecting every 72 m segment
    // out to 176 m made the preferred pass flip sides on every replan.
    // Keep samples at fixed subcell centres. Re-anchoring to the player's
    // fractional offset can make the same narrow pass alternate sides.
    const FVector2D Origin((FMath::FloorToDouble(From.X/Spacing)+.5)*Spacing,
                          (FMath::FloorToDouble(From.Y/Spacing)+.5)*Spacing);
    auto At=[&](int Id){return Origin+FVector2D(Id%Side-Limit,Id/Side-Limit)*Spacing;};
    struct FStep {int Prev=-1,Depth=0;float HeightAc=0;bool Seen=false;};
    TArray<FStep> Steps;Steps.SetNum(Side*Side);
    TArray<int> Open{Center};Steps[Center].Seen=true;
    Sample(Origin,Steps[Center].HeightAc);
    int Best=Center;
    double Nearest=FVector2D::DistSquared(Goal,From);
    for(int I=0;I<Open.Num();++I)
    {
        const int Id=Open[I];
        for(const int Offset:{1,-1,Side,-Side})
        {
            const int Next=Id+Offset;
            if(!Steps.IsValidIndex(Next)||Steps[Next].Seen||FMath::Abs(Next%Side-Id%Side)>1)continue;
            auto& S=Steps[Next];
            if(!Sample(At(Next),S.HeightAc)){S.Seen=true;continue;}
            float Mid;
            if(FMath::Abs(S.HeightAc-Steps[Id].HeightAc)>Spacing*1.13)continue;
            // The midpoint may lie on the cell boundary. Check both sides
            // there so a steep triangle cannot hide between two valid ends.
            const auto A=At(Id),B=At(Next);
            const auto M=(A+B)*.5;
            if(!Sample(M,Mid))continue;
            if((A.X!=B.X?FMath::Fmod(M.X,24.):FMath::Fmod(M.Y,24.))==0. &&
                (!Sample((A+M)*.5,Mid)||!Sample((M+B)*.5,Mid)))continue;
            S.Seen=true;S.Prev=Id;S.Depth=Steps[Id].Depth+1;Open.Add(Next);
            const double D=FVector2D::DistSquared(At(Next),Goal);
            if(D<Nearest){Nearest=D;Best=Next;}
        }
        if(Nearest<Spacing*Spacing)break;
    }
    if(Best==Center)return To;
    // Limit distance along the pass, not across the ridge. A close point
    // on the far side may require leaving the detailed grid to get there.
    // At most 48m of cardinal steps fits its 24m margin on both sides.
    while(Steps[Best].Depth*Spacing>48.)Best=Steps[Best].Prev;
    return At(Best);
}

bool Approach(UACEDatSubsystem* Dat,uint32 Cell,FVector From,FVector2D To,TOptional<double> TargetZ,TArray<FVector>& Path,bool Overland,bool* Loading,TOptional<FVector2D> Objective,uint32 TargetCell,const FPortals& Portals,bool Talk)
{
    if(Loading)*Loading=false;
    Path.Reset();
    if(!Dat||!Dat->IsCellReady()||!Dat->GetPortalDat()||From.ContainsNaN()||To.ContainsNaN()||
        FVector2D::Distance(FVector2D(From),To)>80.)return false;
    // An interior may be well below its landblock (the tower shaft is
    // twenty metres beneath the ground). Try that room's DAT floor first
    // instead of waiting for, or snapping to, the exterior terrain.
    if(!Overland&&uint16(Cell)>=256&&Cell==TargetCell&&TargetZ)
    {
        if(Find(Dat,Cell,From,TargetCell,To,Path)&&
            FMath::Abs((Path.IsEmpty()?From:Path.Last()).Z-TargetZ.GetValue())<1.5)return true;
        Path.Reset();
    }
    if(Overland)To=TerrainAim(Dat,Cell,FVector2D(From),To,Objective);
    FBox2D Region(ForceInit);Region+=FVector2D(From);Region+=To;
    // The only exit can be behind the character on the far side of a building.
    // A tower can be entered from another tower via the wall walk. Include
    // the adjacent building while respecting the local grid's 128 m bound.
    const bool MultiLevel=!Overland&&Talk&&TargetZ&&FMath::Abs(From.Z-*TargetZ)>Height;
    const double SearchMargin=MultiLevel?FMath::Min(32.,(128.-Region.GetSize().GetMax())*.5):
        (Overland||uint16(Cell)>=256?24.:12.);
    Region=Region.ExpandBy(SearchMargin);
    const uint32 Block=Cell&0xffff0000u;
    FGrid Grid;
    Grid.CheckOpenings=MultiLevel;
    FRoomReader Reader(Dat);
    // Place samples in the starting block's frame even if a short approach
    // crosses a landblock seam. Terrain and housing share physical edges.
    TMap<uint32,FACEDatEnvCell> Local;
    TArray<FACEDatRegionSceneryItem> Scenery;
    Local.Add(Block);
    for(int DX=-1;DX<=1;++DX)for(int DY=-1;DY<=1;++DY)
    {
        const int X=int(Block>>24)+DX,Y=int((Block>>16)&255)+DY;
        if(X<0||Y<0||X>255||Y>255)continue;
        const uint32 LB=(uint32(X)<<24)|(uint32(Y)<<16);
        const FVector2D Shift(DX*192.,DY*192.);
        const FBox2D Bounds(Shift,Shift+FVector2D(192,192));
        if(!Region.Intersect(Bounds))continue;
        const auto* Terrain=Dat->FindLandblockMesh(LB);
        if(!Terrain)
        {
            Dat->RequestLandblockMesh(LB);
            if(Bounds.IsInsideOrOn(To)||LB==Block)
            {
                if(Loading)*Loading=true;
                return false;
            }
            continue;
        }
        if(Terrain->BlockWaterType==2)continue;
        // At a water boundary the reported feet can still be on the land
        // plane while the walk grid already uses the submerged contact.
        // Resolve just that start sample, without widening the step tolerance
        // for cliffs or changing the character's actual position.
        if(LB==Block&&uint16(Cell)<256)
        {
            float PlaneZ=0;
            const float Depth=FACELandblockMeshBuilder::GetWaterDepthAc(*Terrain,From.X,From.Y);
            if(Depth>0 && FACELandblockMeshBuilder::SampleHeightAc(*Terrain,From.X,From.Y,PlaneZ)
                && FMath::Abs(From.Z-PlaneZ)<.05)
                From.Z=PlaneZ-Depth;
        }
        Grid.Scan(Region.Overlap(Bounds),[&](FIntPoint XY,FVector2D P)
        {
            const auto UV=P-Shift;
            if(UV.X<0||UV.Y<0||UV.X>=192.||UV.Y>=192.)return;
            float H=0;FVector N;
            if(!FACELandblockMeshBuilder::SampleHeightAc(*Terrain,UV.X,UV.Y,H,&N)||
                N.Z<ACEPluginTerrain::WalkableZ)return;
            if(Overland&&!CornerClear(Dat,Cell,FVector2D(From),P))return;
            // As in ValidateWalkable, actors wade below the water plane.
            H-=FACELandblockMeshBuilder::GetWaterDepthAc(*Terrain,UV.X,UV.Y);
            FNode Sample{FVector(P,H),Block,INDEX_NONE,{}};
            Sample.Terrain=true;
            Grid.Columns.Add(XY,Grid.Nodes.Add(Sample));
        });
        // RegionDesc scenery (including trees) is placed separately from
        // the fixed props in LandblockInfo. Use the same placements as the
        // landblock actor, including per-instance rotation and scale.
        TArray<FACEDatRegionSceneryItem> Items;
        if(Dat->CollectRegionScenery(LB,100.f,Items))
        {
            const auto NearbyScenery=Region.ExpandBy(22.);
            for(auto& Item:Items)
            {
                Item.OriginAc+=FVector(Shift,0.);
                if(NearbyScenery.IsInsideOrOn(FVector2D(Item.OriginAc)))Scenery.Add(Item);
            }
        }
        const auto Info=Dat->GetLandblockInfo(LB);
        if(!Info)continue;
        const FVector3f Offset(float(Shift.X),float(Shift.Y),0.f);
        auto Nearby=[&](FVector3f O){return Region.ExpandBy(22.).IsInside(FVector2D(FVector(O+Offset)));};
        for(const auto& Prop:Info->Objects)if(Nearby(Prop.Origin))
            Local.FindChecked(Block).StaticObjects.Add(FACEDatStab{Prop.Id,Prop.Origin+Offset,Prop.Orientation});
        TArray<uint16> BuildingCells;
        for(const auto& B:Info->Buildings)if(Nearby(B.Origin))
        {
            Local.FindChecked(Block).StaticObjects.Add(FACEDatStab{B.ModelId,B.Origin+Offset,B.Orientation});
            for(uint16 Id:B.PortalCellIds)if(Id>=256&&Id!=65535)BuildingCells.AddUnique(Id);
        }
        for(int I=0;I<BuildingCells.Num()&&I<512;++I)
        {
            FACEDatEnvCell Room;
            if(!Dat->LoadEnvCell(LB|BuildingCells[I],Room))continue;
            for(const auto& Door:Room.CellPortals)
                if(!Door.IsOutsidePortal()&&Door.OtherCellId>=256)BuildingCells.AddUnique(Door.OtherCellId);
            const auto* Shape=Reader.Structure(Room);if(!Shape)continue;
            Room.Origin+=Offset;
            for(auto Prop:Room.StaticObjects)
            {Prop.Origin+=Offset;Local.FindChecked(Block).StaticObjects.Add(Prop);}
            Room.StaticObjects.Reset();
            Local.Add(LB|BuildingCells[I],MoveTemp(Room));
        }
    }
    for(bool Floors:{true,false})
    {
        for(const auto& Pair:Local)if(Pair.Key!=Block)
        {
            const auto& Room=Pair.Value;
            const auto* Shape=Reader.Structure(Room);if(!Shape)continue;
            Faces(Grid,*Shape,Block,Floors,[&](FVector3f V){return FVector(Room.Orientation.RotateVector(V)+Room.Origin);});
        }
        Reader.Props(Grid,Local.FindChecked(Block),Block,Floors);
    }
    // Apply after all floors so a trunk can straddle a block boundary.
    TArray<FACEDatCollisionShape> Shapes;
    for(const auto& Item:Scenery)
    {
        bool BSP=false;
        if(!Dat->GetSetupCollisionShapes(Item.SetupId,Shapes,BSP))continue;
        auto World=[&](FVector3f Origin)
        {
            return Item.OriginAc+Item.Orientation.RotateVector(FVector(Origin)*Item.Scale);
        };
        FRoomReader::Obstacles(Grid,Shapes,World,Item.Scale,Overland?Pitch:0.);
        // Stones and bushes can have a physical mesh with no collision
        // sphere. Block its faces without turning the top into a shortcut.
        if(BSP)Reader.Hull(Grid,Item.SetupId,Block,false,World);
    }
    // Reserve extra room for grid rounding and early waypoint arrival.
    // If already inside, leave only the outward half-plane open. Shrinking
    // the circle would let the solver cut back through it on the next turn.
    for(const auto& Portal:Portals.Obstacles)
    {
        if(Portal.Guid&&Portal.Guid==Portals.Destination)continue;
        const FVector2D Center(Portal.Base);
        const double Margin=Portal.Clearance+1.;
        if(!Region.ExpandBy(Margin).IsInsideOrOn(Center))continue;
        const FVector2D Away=FVector2D(From)-Center;
        const bool Leaving=Away.SizeSquared()<=Margin*Margin&&From.Z+Height>=Portal.Base.Z&&From.Z<=Portal.Base.Z+Portal.Height;
        Grid.Scan(FBox2D(Center,Center).ExpandBy(Margin),[&](FIntPoint XY,FVector2D P)
        {
            if(FVector2D::DistSquared(P,Center)>Margin*Margin)return;
            if(Leaving&&((P-FVector2D(From))|Away)>=0.)return;
            const int* Head=Grid.Columns.Find(XY);
            if(!Head)return;
            for(int I=*Head;I>=0;I=Grid.Nodes[I].Next)
            {
                auto& S=Grid.Nodes[I];
                if(S.P.Z+Height>=Portal.Base.Z&&S.P.Z<=Portal.Base.Z+Portal.Height)S.Blocked=true;
            }
        });
    }
    if(!Grid.Valid)return false;
    Grid.Link(Local);
    // Keep the broken exterior staircase out of ordinary overland searches.
    if(Block==0x709d0000&&TargetZ&&*TargetZ>250.)Grid.LinkJumps(0x709d);
    if(Grid.Solve(From,To,Block,Path,TargetZ,Overland))return true;
    // Below-grade entrances can overlap the exterior model. A wall on the
    // surface must not close an underground ramp. Join the two searches
    // only at an actual outside portal in the interior's room graph.
    // A long trip from a shop has no target room or exact target height.
    // Solve the indoor part up to a real exterior opening, then resume
    // the terrain search on the other side of that same threshold.
    const bool Exiting=uint16(Cell)>=256&&(Overland||(uint16(TargetCell)>0&&uint16(TargetCell)<=64));
    if(!Exiting&&(Overland||!TargetZ))return false;
    const uint32 RoomCell=Exiting?Cell:TargetCell;
    if(uint16(RoomCell)<256||!Local.Contains(RoomCell))return false;
    const uint32 Interior=RoomCell&0xffff0000u;
    const FVector Offset((int(Interior>>24)-int(Block>>24))*192.,
        (int((Interior>>16)&255)-int((Block>>16)&255))*192.,0.);
    auto Inside=[&](uint32 Start,FVector P,TArray<FVector>& Tail)
    {
        if(!Find(Dat,Start,P-Offset,TargetCell,To-FVector2D(Offset),Tail,false,Talk?TargetZ:TOptional<double>()))return false;
        for(auto& StepPoint:Tail)StepPoint+=Offset;
        return FMath::Abs((Tail.IsEmpty()?P:Tail.Last()).Z-TargetZ.GetValue())<1.5;
    };
    if(!Exiting&&uint16(Cell)>=256&&Block==Interior)
    {
        TArray<FVector> Tail;
        if(Inside(Cell,From,Tail)){Path=MoveTemp(Tail);return true;}
    }
    TArray<uint32> Neighbors{RoomCell};
    for(int I=0;I<Neighbors.Num();++I)
    {
        const auto Id=Neighbors[I];
        const auto& Room=Local.FindChecked(Id);
        for(const auto& Portal:Room.CellPortals)
        {
            if(!Portal.IsOutsidePortal())
            {
                const uint32 Next=Interior|Portal.OtherCellId;
                if(Portal.OtherCellId>=256&&Local.Contains(Next))Neighbors.AddUnique(Next);
                continue;
            }
            const auto* Shape=Reader.Structure(Room);
            const auto* Poly=Shape?Shape->Polygons.Find(Portal.PolygonId):nullptr;
            if(!Poly)continue;
            TArray<FVector,TInlineAllocator<8>> Corners;
            double Low=MAX_dbl;
            for(auto V:Poly->VertexIds)if(auto* Vertex=Shape->Vertices.Find(uint16(V)))
            {
                const auto World=FVector(Room.Orientation.RotateVector(Vertex->Origin)+Room.Origin);
                Corners.Add(World);Low=FMath::Min(Low,World.Z);
            }
            FVector Threshold=FVector::ZeroVector;
            int Count=0;
            for(const auto& P:Corners)if(P.Z<=Low+Step){Threshold+=P;++Count;}
            if(Count<2)continue;
            Threshold/=Count;
            // Search in travel order. The closest reachable point to a
            // chest or NPC may be different from a valid starting sample.
            TArray<FVector> Head,Tail;
            if(Exiting)
            {
                if(!Find(Dat,Cell,From,Id,FVector2D(Threshold),Head))continue;
            }
            else if(!Inside(Id,Threshold,Tail))continue;
            for(auto& Node:Grid.Nodes){Node.Cost=MAX_dbl;Node.Prev=INDEX_NONE;}
            if(Exiting)
            {
                if(!Grid.Solve(Threshold,To,Block,Tail,TargetZ,Overland))continue;
            }
            else if(!Grid.Solve(From,FVector2D(Threshold),Block,Head,Threshold.Z))continue;
            if(FVector::Distance(Head.IsEmpty()?From:Head.Last(),Threshold)>1.)continue;
            Path=MoveTemp(Head);
            Path.Add(Threshold);
            Path.Append(Tail);
            return true;
        }
    }
    return false;
}

}
