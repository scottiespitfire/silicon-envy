// Resting centres and pick envelopes on the constrained 1600 x 900 mat.
// The camera and mat move together. Use one layout for projection and input.
struct FToolDock { double X,Y,HalfWidth,HalfHeight; };
constexpr FToolDock ToolDocks[]={
    {},
    { 82.,222.,73.,91.},  // hot air
    {366.,156.,49.,39.},  // exposed pad on its release liner
    { 54.,446.,44.,95.},  // compound
    {1040.,449.,47.,171.}, // PH1, clear of the I/O bracket and left of the parts tray
    {107.,668.,98.,43.},  // riser
    {185.,184.,43.,53.}   // auxiliary
};
