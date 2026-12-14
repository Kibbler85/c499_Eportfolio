DUNGEON ADVENTURES
CS 499 Computer Science Capstone
Milestone Four: Enhancement Three - Databases

Developer: Travis Carmer
Institution: Southern New Hampshire University
Language: C++
Development Environment: Microsoft Visual Studio 2022
Graphics: OpenGL, GLFW, GLEW, and GLM
Database: SQLite
Enhanced Version: Alpha 0.2
Date: November 2026

======================================================================
1. PROJECT OVERVIEW
======================================================================

Dungeon Adventures is a first-person 3D exploration game developed from
an existing CS 330 Computational Graphics and Visualization artifact.
The original project depicted my dog, Luna, in a furnished scene and
focused on transformations, rendering, lighting, materials, and camera
control.

The CS 499 enhancements expanded that project into a playable game.
The first enhancement added interactive exploration and gameplay; the
second introduced procedurally generated rooms and connected hallways;
and the third introduced SQLite persistence for saving and restoring
an ongoing adventure.

======================================================================
2. SUGGESTED SUBMISSION DIRECTORY STRUCTURE
======================================================================

CS499_Milestone_Four_Databases/
|
|-- README_CS499_Milestone_Four.txt
|
|-- Original_CS330_Luna/
|   Original CS 330 artifact, including its source and support files.
|
`-- Enhanced_Dungeon_Adventures_Alpha_0.2/
    Current Alpha 0.2 Visual Studio project with all source code,
    SQLite integration, shaders, textures, project files, and required
    supporting libraries.

Submit the above folders together in a ZIP file. The narrative is
submitted separately as a Microsoft Word document:
CS499_Milestone_Four_Databases_Travis_Carmer.docx

The original and enhanced solutions should be opened separately.
Do not replace the Alpha 0.2 source with older milestone files.

======================================================================
3. DATABASE ENHANCEMENT
======================================================================

The database enhancement adds persistent save and continue behavior
using SQLite, an embedded database that does not require a separate
server.

The implemented save/load workflow preserves the game's relevant
state, including:

- The dungeon generation seed
- The player's saved position
- Inventory and collectible progress
- Additional save variables required to resume the adventure

A loaded game returns to the previously saved adventure rather than
creating an unrelated dungeon layout. This is significant because the
dungeon generator creates different layouts for new seeds.

The implementation demonstrates practical storage and retrieval of
application state from a C++ program. The accompanying narrative
addresses the design decisions, course outcomes, testing, and lessons
learned through this enhancement.

======================================================================
4. GAMEPLAY OVERVIEW
======================================================================

The dungeon contains twelve procedurally generated rooms, including
the entrance, rooms containing six magical collectibles, exploration
rooms, and the Mimic encounter. The player explores the layout,
collects required items, and confronts the Mimic. Obtaining all six
items before that encounter results in victory; encountering the Mimic
too early results in defeat.

The environment uses generated room shapes and corridors, stone walls,
textured surfaces, wooden double doors, torches, and collectible chests.

======================================================================
5. CONTROLS
======================================================================

W       Move forward
A       Move left
S       Move backward
D       Move right
Mouse   Look around
E       Interact with a nearby chest
I       Show inventory in the console
R       Start a new adventure after a game-ending outcome
ESC     Exit the application

Additional save/load commands are provided by the current Alpha 0.2
build. Refer to its in-game or console instructions for the exact keys
or commands, rather than relying on controls from earlier versions.

Debug-only camera and ceiling toggles may be available depending on
the build configuration.

======================================================================
6. DEVELOPMENT REQUIREMENTS
======================================================================

- Microsoft Visual Studio 2022 with C++ development tools
- Windows platform and compatible graphics drivers
- OpenGL, GLFW, GLEW, and GLM
- SQLite dependencies included or configured in the enhanced project
- All original relative-path resources, shaders, textures, and libraries

Use the platform and build configuration supplied in the Visual Studio
solution. Project-dependent external libraries must remain in the
expected directory locations.

======================================================================
7. OPENING AND BUILDING THE PROJECTS
======================================================================

1. Extract the complete ZIP archive without changing its folders.
2. Open the original or enhanced project folder.
3. Open the corresponding Visual Studio solution (.sln) file.
4. Select the platform and build configuration used by the project.
5. Choose Build > Build Solution.
6. Launch the enhanced application through Visual Studio.
7. Follow the game's console or on-screen instructions to start,
   save, or continue an adventure.

If files or libraries cannot be found, check Visual Studio's project-
relative include paths, library paths, working directory, and texture
or shader locations. The two solutions should remain separate.

======================================================================
8. TESTING AND VALIDATION
======================================================================

I tested all of the save variables and confirmed that the game saved
and restored their values correctly. This included the dungeon seed,
player position, and inventory/collectible progress.

Additional Alpha 0.2 gameplay review included eight generated dungeon
seeds with proper generation and five seeds specifically checked for
wooden doors at both ends of hallways. No chest clipping was observed
in the seed review, although occasional wall clipping was later found.

These observations verify tested behavior; they do not claim that every
possible dungeon seed or every form of damaged database file has been
tested. Database safeguards and error paths may be reviewed separately
against the original enhancement plan.

======================================================================
9. CURRENT LIMITATIONS
======================================================================

Alpha 0.2 is a playable academic project rather than a completed
commercial game. Occasional visual wall clipping remains a known issue.
The defect has been treated as cosmetic where it does not obstruct
movement, prevent collectible access, or compromise game progress.

The primary purpose of Milestone Four is demonstrating SQLite-based
persistence and the ability to restore a saved application state.
Further visual polish is outside the database enhancement scope.

======================================================================
10. ACADEMIC PURPOSE AND SUBMISSION
======================================================================

This submission demonstrates the progression from the original CS 330
Luna scene to a C++ game incorporating software engineering, procedural
generation, and relational database persistence.

Milestone Four requires the complete original and enhanced technical
artifact files in a ZIP, plus a separate Microsoft Word narrative.
The narrative explains artifact selection, improvements, relevant
course outcomes, challenges, and learning.

The technical project ZIP must be prepared from the CURRENT working
Alpha 0.2 Visual Studio project; this README and the narrative alone
are not a substitute for the code submission.

======================================================================
CS 499 MILESTONE FOUR SUBMISSION
Southern New Hampshire University
Travis Carmer
======================================================================
