# Viscometer report template
Build:  latexmk -pdf main.tex      (or Overleaf: set main.tex as the main file)
See `library_guide.tex` (compile it) for a visual demo of every macro.

- main.tex              : metadata + \input of each section (order = report order)
- preamble/viscolib.sty : shared library (packages, colours, units, figure/table macros)
- sections/*.tex        : one file per section; each uses the library automatically
- figures/              : images (file name WITH extension); missing images show a placeholder box
- figures/team/         : member photos m1.jpg ... m8.jpg
Before submitting: \usepackage[final]{preamble/viscolib} hides TODO/owner tags.

## Tables  (navy header row, orange first column, black grid, like the reference)
\begin{vtab}{Caption}{label}{4}          % 4 = number of columns
\vhead Name & A & B & Diff \rr           % header row
Row 1 & 15 & 10 & \vneg{-5} \rr          % one line per row, always end with \rr
\end{vtab}
- more rows: add lines.  more columns: raise the number and add "& cell" to every row.
- \begin{vtabplain}...\end{vtabplain}: same without the coloured first column.
- \vneg{..} red text, \vpos{..} green text.  Reference with \cref{tab:label}.

## Colours (change in main.tex right after \usepackage{...viscolib}, or in viscolib.sty)
\colorlet{vTableHead}{...}  header row      \colorlet{vTableSide}{...}  first column
\colorlet{vRule}{...}       header line     \colorlet{vSubHeading}{...} subsection titles
\colorlet{vHeading}{...}    section titles  \colorlet{vTableLine}{...}  grid lines
Base colours: vNavy, vOrange, vBlue (use e.g. \colorlet{vRule}{vNavy}).

## Figures / units / helpers
\fig[0.7\linewidth]{file.png}{Caption}{label}              -> \cref{fig:label}
\figwrap[r]{0.4\linewidth}{file.png}{Caption}{label}       -> text wraps around the figure
\figtwo{a.jpg}{(a)}{b.jpg}{(b)}{Main caption}{label}
\SI{25}{\celsius} \SI{1.5}{\cP} \SI{3}{\cSt} \SI{120}{\rpm} \SI{750}{\EGP}
\todo{..} \owner{Mechanical} \tbd \begin{infobox}{Title}..\end{infobox} \memberbox{Name}{team/m1.jpg}{Subteam}{Text}
