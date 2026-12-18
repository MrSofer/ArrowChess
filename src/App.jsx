import React, {useEffect, useState} from "react";
//import {useWindowDimensions} from "react-native";
import "./styles.css";

const initialBoard = [
    "R", "N", "B", "Q", "K", "B", "N", "R",
    "P", "P", "P", "P", "P", "P", "P", "P",
    "",  "",  "",  "",  "",  "",  "",  "",
    "",  "",  "",  "",  "",  "",  "",  "",
    "",  "",  "",  "",  "",  "",  "",  "",
    "",  "",  "",  "",  "",  "",  "",  "",
    "p", "p", "p", "p", "p", "p", "p", "p",
    "r", "n", "b", "q", "k", "b", "n", "r"
];


function Square({color, value, isChosen, isLegalMove, isPromotionSquare, onSquareClick, selectedPiece}){

    const boardColors = {
        light: "#FFE9CC",
        dark: "#A6845E"
    };

    const PIECES = {
        "P": "../images/white pawn.svg",
        "p": "../images/black pawn.svg",
        "N": "../images/white knight.svg",
        "n": "../images/black knight.svg",
        "B": "../images/white bishop.svg",
        "b": "../images/black bishop.svg",
        "R": "../images/white rook.svg",
        "r": "../images/black rook.svg",
        "Q": "../images/white queen.svg",
        "q": "../images/black queen.svg",
        "K": "../images/white king.svg",
        "k": "../images/black king.svg",
    };

    const isEmpty = value === "";

    const promotionShadow = isPromotionSquare && (selectedPiece === "P" || selectedPiece === "p");

    return (
        <button style={{
                    height:"90px",
                    width:"90px",
                    borderRadius: 0,
                    backgroundColor:boardColors[color],
                    display: "flex",
                    alignItems: "center",
                    justifyContent: "center",
                    border: "none",
                    padding: 0,
                    position: "relative"
                }}
                className={`square ${isChosen ? "square-chosen" : "square-not-chosen"}`}
                onClick={onSquareClick}
        >

            {isLegalMove && (
                <img
                    src={isEmpty ? (promotionShadow ? "../images/shadow rook.svg" : "../images/shadow_empty.png") : "/../images/shadow_take.png" }
                    alt="legal move"
                    style={{
                        position: "absolute",
                        width: isEmpty ? ( promotionShadow ? "80%" : "50%") : "60%",
                        height: isEmpty ? ( promotionShadow ? "80%" : "50%") : "60%",
                        zIndex: 1,
                        //opacity: 0.7,
                        pointerEvents: "none"
                    }}
                />
            )}

            {value &&
                (<img src={PIECES[value]}
                      alt={value}
                      style={{
                        position: "relative",
                        width:"80%",
                        height:"80%",
                        backgroundSize: "600% 200%",
                        imageRendering: "smooth",
                        objectFit: "contain",
                        zIndex: 2,
                        pointerEvents: "none"
                      }}
                />)
            }
        </button>
    )
}

function Board({squares,onBoardClick,legalMoves,selectedSquare}){


    return (
        <div className="parent-container">
            <div className={"chess-board"}>
                {squares.map((piece , index) => {
                    const selectedPiece = selectedSquare !== null ? squares[selectedSquare] : null;
                    const row = Math.floor(index / 8);
                    const col = index % 8;
                    const isDark = (row+col) % 2 === 0;
                    const isLegal = legalMoves.includes(index);
                    const isPromotionSquare = row === 0 || row === 7;

                    return(
                        <Square
                            key={index}
                            value={piece}
                            color={isDark ? "dark" : "light"}
                            isChosen={selectedSquare === index && piece !== ""} /*todo: can't choose a piece which is not yours*/
                            isLegalMove={isLegal}
                            selectedPiece={selectedPiece}
                            isPromotionSquare={isPromotionSquare}
                            onSquareClick={() => {onBoardClick(index)}}
                        />
                    );
                })}
            </div>
        </div>
    )
}

export default function App() {

    const [squares, setSquares] = useState(initialBoard)
    const [selectedSquare, setSelectedSquare] = useState(null);
    const [legalMoves, setLegalMoves] = useState([]);

    const requestOptions = {
        method:"POST",
        headers:{"Content-Type": "application/json"}
    }

    useEffect(()=>{
            fetch("http://localhost:8000/reset",{method:"GET"}).catch(e => console.log("error - board reset"));
        },[]);

    async function handleBoardClick(i){
        let requestBody, response, json;
        if (legalMoves.includes(i)){

            try {

            requestBody = JSON.stringify({
                moving_piece:selectedSquare,
                moving_to:i
                    });

            requestOptions["body"] = requestBody;

            response = await fetch("http://localhost:8000/move",requestOptions);
            json = await response.json();
            }
            catch {
                return;
            }
            const updatedBoard = json["updated_board"]
            setSquares(updatedBoard)
            setLegalMoves([]);
            setSelectedSquare(null);
            return;
        }
        if (i === selectedSquare) {setSelectedSquare(null); setLegalMoves([]); return;} // deselect a piece
        setSelectedSquare(i);
        try{
            requestBody = JSON.stringify({index:i});
            requestOptions["body"] = requestBody
            response = await fetch("http://localhost:8000/get_moves",requestOptions);
            json = await response.json();
            setLegalMoves(json.moves);
        }
        catch{
            setSelectedSquare(null);
            setLegalMoves([]);
        }
    }

    return (
        <Board
            squares={squares}
            selectedSquare={selectedSquare}
            legalMoves={legalMoves}
            onBoardClick={(index) => handleBoardClick(index)}
        />

    )
}
