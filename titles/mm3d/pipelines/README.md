# Observed pipelines

`observed-pipelines.json` lists 4961 pipelines Majora's Mask 3D asks for that
the shader corpus of the original release does not know. They were recorded on
a tour of the game's areas, transformations, menus and songs. The first recorder refused
every pipeline that used the surface lighting of this title, so each of them
was built during play, at about half a second apiece.

Give the file to Forge as a further manifest beside the corpus, as
`forge/shader-corpus/pipelines-1.json`. Every entry holds hashes, sizes and
render state only: no shader text and nothing from the game.

It was recorded with one set of graphics settings. Other settings ask for
other pipelines, which are still built during play the first time.
