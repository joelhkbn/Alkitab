// A big rabbit hugging a sleepy little one. Hand-drawn in a 100-unit square;
// no external images, font dependencies, or changes to the caller's transform.
bool draw_warm_pair(Graphics& gfx, float x, float y, float side) {
    if (!(side > 0.0f)) return false;
    const float k = side / 100.0f;
    const Color ink(68, 45, 48), cinnamon(218, 151, 115), cream(255, 251, 233);
    const Color rose(247, 175, 155), blush(255, 180, 157), mint(138, 193, 166);
    const Color coral(236, 108, 110), shade(201, 126, 95), sea(75, 137, 120);
    bool ok = true;
    auto check = [&](Status s) { if (s != Ok) ok = false; };
    auto point = [&](float u, float v) { return PointF(x + u * k, y + v * k); };
    auto shape = [&](Color color, float width, std::initializer_list<PointF> points,
                     bool closed = true) {
        if (points.size() < 4 || (points.size() - 1) % 3 != 0) {
            ok = false;
            return;
        }
        GraphicsPath path;
        const PointF* p = points.begin();
        auto at = [&](int i) { return point(p[i].X, p[i].Y); };
        for (int i = 0; i + 3 < static_cast<int>(points.size()); i += 3)
            check(path.AddBezier(at(i), at(i+1), at(i+2), at(i+3)));
        if (closed) {
            check(path.CloseFigure());
            SolidBrush fill(color);
            check(gfx.FillPath(&fill, &path));
        }
        if (width > 0.0f) {
            Pen pen(closed ? ink : color, width * k);
            check(pen.SetLineJoin(LineJoinRound));
            check(pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound));
            check(gfx.DrawPath(&pen, &path));
        }
    };
    auto oval = [&](Color color, float u, float v, float w, float h) {
        SolidBrush fill(color);
        check(gfx.FillEllipse(&fill, x + (u - w/2)*k, y + (v - h/2)*k, w*k, h*k));
    };
    // Floating hearts and a soft grounding shadow.
    oval(Color(49, 146, 90, 66), 51, 91, 82, 6);
    shape(coral, 1.2f, {{74,15},{76,9},{85,11},{82,18},{81,21},{76,24},{72,26},
                        {69,22},{64,18},{65,14},{66,9},{72,10},{74,15}});
    shape(rose, 1.1f, {{88,24},{89,20},{94,20},{94,24},{94,27},{91,29},{88,31},
                       {86,29},{83,27},{83,25},{83,22},{86,21},{88,24}});
    shape(coral, 1.1f, {{10,56},{7,52},{3,55},{5,59},{6,61},{9,62},{12,63},
                        {14,60},{16,56},{14,55},{13,54},{11,54},{10,56}});
    // Parent, far arm and floppy ears.
    shape(cinnamon, 1.65f, {{23,52},{16,60},{11,70},{15,80},{18,90},{29,93},{47,92},
                            {60,93},{82,92},{89,82},{96,71},{78,56},{57,55},
                            {45,52},{36,50},{23,52}});
    shape(shade, 0, {{17,78},{20,83},{32,89},{45,88},{53,88},{57,87},{64,84},
                     {59,93},{20,95},{17,78}});
    shape(cinnamon, 1.7f, {{22,30},{13,21},{9,9},{15,7},{22,4},{30,15},{34,25},
                            {36,24},{39,24},{42,24},{42,15},{46,4},{53,5},
                            {62,6},{57,22},{53,28},{63,33},{68,45},{62,54},
                            {54,65},{30,66},{18,56},{9,49},{11,36},{22,30}});
    shape(rose, 0, {{25,27},{20,22},{14,12},{18,12},{22,12},{28,23},{29,26},
                    {27,26},{26,27},{25,27}});
    shape(rose, 0, {{46,24},{46,19},{50,9},{53,10},{56,11},{51,22},{49,25},
                    {48,25},{47,24},{46,24}});
    // Curved closed eyes, nose and sleepy smile.
    oval(Color(236, 124, 113), 25, 49, 8, 4);
    oval(Color(236, 124, 113), 56, 43, 7, 4);
    shape(ink, 1.55f, {{26,42},{28,45},{31,45},{33,41}}, false);
    shape(ink, 1.55f, {{46,34},{48,37},{51,37},{53,33}}, false);
    shape(ink, 0, {{39,45},{39,43},{44,42},{44,44},{44,46},{42,47},{42,47},
                   {41,47},{39,46},{39,45}});
    shape(ink, 1.16f, {{38,49},{39,51},{42,50},{42,47},{43,50},{46,49},{47,47}}, false);
    // Little rabbit tucked against the parent's cheek.
    shape(cream, 1.55f, {{55,72},{51,76},{49,83},{51,87},{54,94},{75,94},{81,90},
                          {86,86},{86,77},{82,70},{77,66},{60,65},{55,72}});
    shape(cream, 1.6f, {{55,54},{51,50},{44,41},{48,39},{52,36},{60,45},{63,49},
                         {66,48},{69,48},{72,49},{76,40},{84,32},{88,36},
                         {92,40},{86,48},{82,53},{93,61},{90,70},{84,74},
                         {77,80},{59,80},{53,74},{46,69},{46,59},{55,54}});
    shape(blush, 0, {{57,52},{54,49},{48,42},{50,42},{52,41},{57,47},{60,50},
                     {59,51},{58,51},{57,52}});
    shape(blush, 0, {{76,50},{78,46},{84,38},{86,39},{88,40},{82,48},{79,51},
                     {78,51},{77,50},{76,50}});
    oval(blush, 55, 66, 6, 3.1f);
    oval(blush, 81, 66, 6, 3.1f);
    shape(ink, 1.35f, {{56,61},{57,64},{60,64},{62,61}}, false);
    shape(ink, 1.35f, {{74,61},{75,64},{78,64},{80,61}}, false);
    oval(ink, 68, 65, 3.5f, 2.3f);
    shape(ink, 1.05f, {{65,68},{66,69},{68,68},{68,66},{68,68},{70,69},{71,68}}, false);
    shape(mint, 1.3f, {{57,76},{63,78},{75,78},{80,75},{83,75},{84,79},{82,80},
                        {79,82},{76,82},{74,82},{77,84},{78,87},{77,88},
                        {75,90},{71,90},{70,88},{69,86},{68,83},{68,82},
                        {61,82},{53,81},{57,76}});
    shape(sea, 1.1f, {{68,81},{68,80},{67,80},{67,79}}, false);
    // Both paws curl around the little one.
    shape(cinnamon, 0, {{24,67},{29,75},{40,78},{52,74},{63,70},{65,81},{57,85},
                         {46,91},{24,86},{21,78},{21,74},{22,70},{24,67}});
    shape(ink, 1.6f, {{24,67},{29,75},{40,78},{52,74},{63,70},{65,81},{57,85},
                       {46,91},{24,86},{21,78}}, false);
    shape(ink, 0.98f, {{61,78},{60,78},{59,78},{58,79}}, false);
    shape(ink, 0.98f, {{60,82},{59,82},{58,82},{57,83}}, false);
    shape(cinnamon, 1.5f, {{89,71},{85,70},{80,73},{80,78},{80,83},{88,83},{91,77},
                            {92,75},{92,72},{89,71}});
    shape(ink, 1.0f, {{81,76},{82,76},{83,76},{84,77}}, false);
    return ok;
}
